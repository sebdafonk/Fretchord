// FretChord VST3 : MIDI in -> accords de guitare -> MIDI out
#include "public.sdk/source/vst/vstsinglecomponenteffect.h"
#include "public.sdk/source/common/pluginview.h"
#include "public.sdk/source/main/pluginfactory.h"
#include "pluginterfaces/base/ustring.h"
#include "pluginterfaces/base/ibstream.h"
#include "pluginterfaces/gui/iplugviewcontentscalesupport.h"
#include "pluginterfaces/vst/ivstevents.h"
#include "pluginterfaces/vst/ivstmidicontrollers.h"
#include "pluginterfaces/vst/ivstparameterchanges.h"
#include "pluginterfaces/vst/ivstprocesscontext.h"
#include "ysfx.h"
#include "fire.h"
#include "script.h"
#include <windowsx.h>
#include <shellapi.h>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <deque>
#include <mutex>

extern const char* ysfx_embedded_source;
using namespace Steinberg;
using namespace Steinberg::Vst;

static const FUID kUID(0x7C1E52A4, 0x93B84D0F, 0xA6D1F0E2, 0x5B3C8A71);
enum { kNumSliders = 15, kCCBase = 1000, kNumCC = 130, kBaseW = 1024, kBaseH = 660, kDirect = 14, kCtlMode = 9 };
static double nowMs() { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
static std::wstring wide(const std::string& s) { int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0); std::wstring w((size_t)n, 0); MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), &w[0], n); return w; }
static HINSTANCE thisModule() { HMODULE m = nullptr; GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCWSTR)&thisModule, &m); return m; }

// Dossier des images et des manuels : FretChord.vst3/Contents/Resources
static std::wstring resourceDir() {
    wchar_t w[1024]; DWORD n = GetModuleFileNameW(thisModule(), w, 1024);
    std::wstring d(w, n < 1024 ? n : 0);
    for (int i = 0; i < 2; ++i) { size_t k = d.find_last_of(L"\\/"); d.resize(k == d.npos ? 0 : k); }   // x86_64-win, puis Contents
    return d.empty() ? d : d + L"\\Resources\\";
}
// Le script, avec le chemin des images
static const char* scriptText() {
    static std::string s;
    if (!s.empty()) return s.c_str();
    s = kScript;
    std::wstring d = resourceDir(); if (d.empty()) return s.c_str();
    int m = WideCharToMultiByte(CP_UTF8, 0, d.data(), (int)d.size(), nullptr, 0, nullptr, nullptr);
    std::string u((size_t)m, 0); WideCharToMultiByte(CP_UTF8, 0, d.data(), (int)d.size(), &u[0], m, nullptr, nullptr);
    std::replace(u.begin(), u.end(), '\\', '/');
    size_t k = s.find("//@RES@");
    if (k != s.npos) s.replace(k, 7, "strcpy(#res, \"" + u + "fretchord_\");");
    return s.c_str();
}
// Manuel ou page de dons : gfx_showmenu("@fr"), "@en", "@ko". Renvoie 2 si c'est ouvert, 1 sinon.
static int32_t openExternal(char k) {
    std::wstring t = k == 'k' ? std::wstring(L"https://ko-fi.com/dafonk") : resourceDir() + (k == 'f' ? L"FretChord-Manuel.pdf" : L"FretChord-Manual.pdf");
    return (INT_PTR)ShellExecuteW(nullptr, L"open", t.c_str(), nullptr, nullptr, SW_SHOWNORMAL) > 32 ? 2 : 1;
}

class FretChord : public SingleComponentEffect, public IMidiMapping {
public:
    static FUnknown* createInstance(void*) { return (IAudioProcessor*)new FretChord; }
    ysfx_t* fx = nullptr;
    std::mutex mx;                         // protege le moteur (audio, etat, interface hors @gfx)
    std::atomic<double> lastProcess{0};
    std::atomic<bool> uiBusy{false};       // @gfx en cours (hors menu ouvert)
    int viewW = 0, viewH = 0;

    FretChord() { for (auto& e : echoVal) e = -1; for (auto& e : echoT) e = 0; }
    ~FretChord() override { freeEngine(); }

    tresult PLUGIN_API initialize(FUnknown* ctx) SMTG_OVERRIDE {
        tresult r = SingleComponentEffect::initialize(ctx);
        if (r != kResultOk) return r;
        addEventInput(STR16("MIDI In"), 16);
        addEventOutput(STR16("MIDI Out"), 16);
        addAudioOutput(STR16("Silent Out"), SpeakerArr::kStereo);   // exige par de nombreux logiciels
        processContextRequirements.needTempo().needTransportState().needProjectTimeMusic();

        ysfx_config_t* cfg = ysfx_config_new();
        { static std::mutex lm; std::lock_guard<std::mutex> g(lm);
          fx = ysfx_new(cfg); ysfx_embedded_source = scriptText();
          bool ok = ysfx_load_file(fx, "embedded", 0) && ysfx_compile(fx, 0);
          ysfx_config_free(cfg);
          if (!ok) return kResultFalse; }
        ysfx_set_sample_rate(fx, 44100); ysfx_set_block_size(fx, 512);
        ysfx_set_midi_capacity(fx, 1 << 18, true);
        ysfx_init(fx);
        vIn = ysfx_find_var(fx, "vst_in"); vOut = ysfx_find_var(fx, "vst_out"); vFull = ysfx_find_var(fx, "fire_full");

        for (int i = 0; i < kNumSliders; ++i) {
            ysfx_slider_get_range(fx, i, &rg[i]);
            std::string nm = ysfx_slider_get_name(fx, i); if (!nm.empty() && nm[0] == '-') nm.erase(0, 1);
            String128 t{}; UString(t, 128).fromAscii(nm.c_str());
            Parameter* p;
            uint32_t ne = ysfx_slider_is_enum(fx, i) ? ysfx_slider_get_enum_size(fx, i) : 0;
            if (ne) {
                auto* l = new StringListParameter(t, i, nullptr, ParameterInfo::kCanAutomate | ParameterInfo::kIsList);
                for (uint32_t k = 0; k < ne; ++k) { String128 e{}; UString(e, 128).fromAscii(ysfx_slider_get_enum_name(fx, i, k)); l->appendString(e); }
                p = l; p->getInfo().defaultNormalizedValue = toN(i, rg[i].def); p->setNormalized(toN(i, rg[i].def));
            } else {
                p = new RangeParameter(t, i, nullptr, rg[i].min, rg[i].max, rg[i].def, (int32)std::lround((rg[i].max - rg[i].min) / rg[i].inc), ParameterInfo::kCanAutomate);
                p->setPrecision(0);
            }
            parameters.addParameter(p);
        }
        for (int c = 0; c < kNumCC; ++c) {                          // entree des CC, invisible
            char b[32]; if (c < 128) snprintf(b, sizeof b, "MIDI CC %d", c); else strcpy(b, c == 128 ? "MIDI Aftertouch" : "MIDI Pitch Bend");
            String128 t{}; UString(t, 128).fromAscii(b);
            parameters.addParameter(t, nullptr, 0, c == 129 ? 0.5 : 0, ParameterInfo::kIsHidden, kCCBase + c);
        }
        sync();
        fire.start();
        return kResultOk;
    }
    tresult PLUGIN_API terminate() SMTG_OVERRIDE { freeEngine(); return SingleComponentEffect::terminate(); }

    // ---------------------------------------------------------------- configuration
    tresult PLUGIN_API canProcessSampleSize(int32 s) SMTG_OVERRIDE { return s == kSample32 || s == kSample64 ? kResultTrue : kResultFalse; }
    tresult PLUGIN_API setBusArrangements(SpeakerArrangement* in, int32 ni, SpeakerArrangement* out, int32 no) SMTG_OVERRIDE {
        if (ni != 0 || no != 1 || (out[0] != SpeakerArr::kStereo && out[0] != SpeakerArr::kMono)) return kResultFalse;
        return SingleComponentEffect::setBusArrangements(in, ni, out, no);
    }
    tresult PLUGIN_API setupProcessing(ProcessSetup& s) SMTG_OVERRIDE {
        std::lock_guard<std::mutex> g(mx);
        if (fx) {
            ysfx_state_t* st = ysfx_save_state(fx);
            ysfx_set_sample_rate(fx, s.sampleRate); ysfx_set_block_size(fx, (uint32_t)std::max<int32>(1, s.maxSamplesPerBlock));
            ysfx_init(fx); ysfx_load_state(fx, st); ysfx_state_free(st);
        }
        return SingleComponentEffect::setupProcessing(s);
    }
    tresult PLUGIN_API setActive(TBool on) SMTG_OVERRIDE { if (on) panicNext = true; return SingleComponentEffect::setActive(on); }
    tresult PLUGIN_API setProcessing(TBool) SMTG_OVERRIDE { return kResultOk; }

    tresult PLUGIN_API getMidiControllerAssignment(int32 bus, int16, CtrlNumber c, ParamID& id) SMTG_OVERRIDE {
        if (bus != 0 || c < 0 || c >= kNumCC) return kResultFalse;
        id = kCCBase + c; return kResultTrue;
    }

    // ---------------------------------------------------------------- etat
    tresult PLUGIN_API getState(IBStream* s) SMTG_OVERRIDE {
        if (!s || !fx) return kResultFalse;
        std::vector<uint8_t> b; auto put = [&](const void* p, size_t n) { b.insert(b.end(), (const uint8_t*)p, (const uint8_t*)p + n); };
        { std::lock_guard<std::mutex> g(mx);
          ysfx_state_t* st = ysfx_save_state(fx);
          put("FCH1", 4); uint32_t n = st->slider_count, dn = (uint32_t)st->data_size; put(&n, 4);
          for (uint32_t i = 0; i < n; ++i) { put(&st->sliders[i].index, 4); double v = st->sliders[i].value; put(&v, 8); }
          put(&dn, 4); put(st->data, dn); ysfx_state_free(st); }
        int32 w = 0; return s->write(b.data(), (int32)b.size(), &w) == kResultOk && w == (int32)b.size() ? kResultOk : kResultFalse;
    }
    tresult PLUGIN_API setState(IBStream* s) SMTG_OVERRIDE {
        if (!s || !fx) return kResultFalse;
        std::vector<uint8_t> b; uint8_t t[4096]; int32 n = 0;
        while (s->read(t, sizeof t, &n) == kResultOk && n > 0 && b.size() < (1u << 20)) b.insert(b.end(), t, t + n);
        size_t p = 0; auto get = [&](void* d, size_t k) { if (p + k > b.size()) return false; memcpy(d, &b[p], k); p += k; return true; };
        char mg[4]; uint32_t cnt = 0, dn = 0;
        if (!get(mg, 4) || memcmp(mg, "FCH1", 4) || !get(&cnt, 4) || cnt > 256) return kResultFalse;
        std::vector<ysfx_state_slider_t> sl(cnt);
        for (auto& x : sl) { double v = 0; if (!get(&x.index, 4) || !get(&v, 8)) return kResultFalse; if (x.index < kNumSliders) v = std::isfinite(v) ? std::min(rg[x.index].max, std::max(rg[x.index].min, v)) : rg[x.index].def; x.value = v; }
        if (!get(&dn, 4) || p + dn > b.size() || dn != dataSize()) return kResultFalse;
        std::vector<uint8_t> d(b.begin() + p, b.begin() + p + dn);
        { std::lock_guard<std::mutex> g(mx);
          ysfx_state_t st{sl.data(), cnt, d.data(), dn}; ysfx_load_state(fx, &st); if (vFull) *vFull = 1; for (auto& e : echoVal) e = -1; }
        sync();
        if (componentHandler) componentHandler->restartComponent(kParamValuesChanged);
        return kResultOk;
    }
    tresult PLUGIN_API setComponentState(IBStream*) SMTG_OVERRIDE { return kResultOk; }

    // ---------------------------------------------------------------- traitement
    tresult PLUGIN_API process(ProcessData& data) SMTG_OVERRIDE {
        if (!fx) return kResultFalse;
        std::lock_guard<std::mutex> g(mx);
        lastProcess = nowMs();
        ev.clear();
        if (IParameterChanges* pc = data.inputParameterChanges)
            for (int32 i = 0, n = pc->getParameterCount(); i < n; ++i) {
                IParamValueQueue* q = pc->getParameterData(i); if (!q) continue;
                ParamID id = q->getParameterId(); int32 np = q->getPointCount(), ofs; ParamValue v;
                if (id < kNumSliders) {
                    bool ok = false; for (int32 k = 0; k < np; ++k) ok = q->getPoint(k, ofs, v) == kResultTrue || ok;   // la derniere valeur l'emporte
                    if (ok) {
                        double x = fromN(id, v);
                        // notre propre changement qui revient : l'interface a peut-etre deja avance
                        if (!(echoVal[id] == x && nowMs() - echoT[id] < 500)) { ysfx_slider_set_value(fx, id, x); reported[id] = x; }
                    }
                } else if (id >= kCCBase && id < kCCBase + kNumCC)
                    for (int32 k = 0; k < np; ++k) if (q->getPoint(k, ofs, v) == kResultTrue) {
                        int c = (int)id - kCCBase; Ev e; e.ofs = ofs;
                        if (c < 128) e.set(0xB0 | ccChan, c, (int)std::lround(v * 127));
                        else if (c == 128) { e.set(0xD0 | ccChan, (int)std::lround(v * 127), 0); e.n = 2; }
                        else { int b = (int)std::lround(v * 16383); e.set(0xE0 | ccChan, b & 127, b >> 7); }
                        ev.push_back(e);
                    }
            }
        if (data.numSamples <= 0) return kResultOk;
        if (IEventList* l = data.inputEvents)
            for (int32 i = 0, n = l->getEventCount(); i < n; ++i) {
                Event x{}; if (l->getEvent(i, x) != kResultOk) continue;
                Ev e; e.ofs = x.sampleOffset;
                switch (x.type) {
                    case Event::kNoteOnEvent: { ccChan = x.noteOn.channel & 15; int v = (int)std::lround(x.noteOn.velocity * 127); e.set((v > 0 ? 0x90 : 0x80) | ccChan, x.noteOn.pitch, v); break; }
                    case Event::kNoteOffEvent: e.set(0x80 | (x.noteOff.channel & 15), x.noteOff.pitch, 0); break;
                    case Event::kPolyPressureEvent: e.set(0xA0 | (x.polyPressure.channel & 15), x.polyPressure.pitch, (int)std::lround(x.polyPressure.pressure * 127)); break;
                    default: continue;
                }
                ev.push_back(e);
            }
        uint32_t m; const double mode = ysfx_slider_get_value(fx, kCtlMode); const bool novation = mode > 2.5;   // SL MK3 : toujours en direct
        const bool direct = novation || (ysfx_slider_get_value(fx, kDirect) > 0.5 && mode < 0.5);
        fire.want(direct, novation);
        while (fire.in.pop(m)) if (direct) { Ev e; e.ofs = 0; e.set(m & 255, (m >> 8) & 127, (m >> 16) & 127); int h = e.d[0] >> 4; if (h == 8 || h == 9 || h == 11) ev.push_back(e); }
        std::stable_sort(ev.begin(), ev.end(), [](const Ev& a, const Ev& b) { return a.ofs < b.ofs; });
        if (panicNext.exchange(false)) { uint8_t p[3] = {0xB0, 123, 0}; send(0, p, 3); }
        for (auto& e : ev) send(std::min(std::max(e.ofs, 0), data.numSamples - 1), e.d, e.n);

        ysfx_time_info_t ti{}; ti.tempo = 120; ti.playback_state = ysfx_playback_paused; ti.time_signature[0] = ti.time_signature[1] = 4;
        if (auto* c = data.processContext) {
            if ((c->state & ProcessContext::kTempoValid) && c->tempo > 0) ti.tempo = c->tempo;
            if (c->state & ProcessContext::kPlaying) ti.playback_state = (c->state & ProcessContext::kRecording) ? ysfx_playback_recording : ysfx_playback_playing;
            ti.time_position = c->projectTimeSamples / std::max(1.0, processSetup.sampleRate);
            if (c->state & ProcessContext::kProjectTimeMusicValid) ti.beat_position = c->projectTimeMusic;
        }
        cycle(ti, (uint32_t)data.numSamples, data.outputEvents);
        if (!uiBusy) for (int i = 0; i < kNumSliders; ++i) {         // changements venus du controleur
            double v = ysfx_slider_get_value(fx, i);
            if (v != reported[i]) { reported[i] = v; audioDirty |= 1u << i; int32 ix = 0; if (data.outputParameterChanges) { ParamID id = i; if (auto* q = data.outputParameterChanges->addParameterData(id, ix)) q->addPoint(data.numSamples - 1, toN(i, v), ix); } }
        }
        for (int32 b = 0; b < data.numOutputs; ++b) {
            AudioBusBuffers& o = data.outputs[b];
            for (int32 c = 0; c < o.numChannels; ++c) { void* p = data.symbolicSampleSize == kSample64 ? (void*)o.channelBuffers64[c] : (void*)o.channelBuffers32[c]; if (p) memset(p, 0, (size_t)data.numSamples * (data.symbolicSampleSize == kSample64 ? 8 : 4)); }
            o.silenceFlags = o.numChannels >= 64 ? ~0ull : (1ull << o.numChannels) - 1;
        }
        return kResultOk;
    }

    // Appele par l'interface, 30 fois par seconde
    void uiSnapshot(double* v) { for (int i = 0; i < kNumSliders; ++i) v[i] = ysfx_slider_get_value(fx, i); }
    void uiPublish(const double* before) {                           // reglages changes a la souris
        for (int i = 0; i < kNumSliders; ++i) {
            double v = ysfx_slider_get_value(fx, i); uint32_t bit = 1u << i;
            bool viaAudio = (audioDirty.fetch_and(~bit) & bit) != 0;
            if (v == before[i]) { if (viaAudio) setParamNormalized(i, toN(i, v)); continue; }        // deja transmis par process()
            reported[i] = v; echoVal[i] = v; echoT[i] = nowMs();
            beginEdit(i); setParamNormalized(i, toN(i, v)); performEdit(i, toN(i, v)); endEdit(i);
        }
        if (uint64_t c = ysfx_fetch_slider_changes(fx)) { (void)c; }
        ysfx_fetch_slider_automations(fx);
    }
    void uiIdle() {                                                  // moteur audio a l'arret : l'interface reste vivante
        if (nowMs() - lastProcess < 400) return;
        std::lock_guard<std::mutex> g(mx);
        const double mode = ysfx_slider_get_value(fx, kCtlMode); const bool novation = mode > 2.5;
        fire.want(novation || (ysfx_slider_get_value(fx, kDirect) > 0.5 && mode < 0.5), novation);
        uint32_t m; while (fire.in.pop(m)) { uint8_t d[3] = {(uint8_t)m, (uint8_t)(m >> 8), (uint8_t)(m >> 16)}; int h = d[0] >> 4; if (h == 8 || h == 9 || h == 11) send(0, d, 3); }
        ysfx_time_info_t ti{}; ti.tempo = 120; ti.playback_state = ysfx_playback_paused; ti.time_signature[0] = ti.time_signature[1] = 4;
        cycle(ti, ysfx_get_block_size(fx), nullptr);
    }

    IPlugView* PLUGIN_API createView(FIDString name) SMTG_OVERRIDE;

    OBJ_METHODS(FretChord, SingleComponentEffect)
    DEFINE_INTERFACES
        DEF_INTERFACE(IMidiMapping)
    END_DEFINE_INTERFACES(SingleComponentEffect)
    REFCOUNT_METHODS(SingleComponentEffect)

private:
    struct Ev { int32 ofs = 0; int n = 3; uint8_t d[3]; void set(int a, int b, int c) { d[0] = (uint8_t)a; d[1] = (uint8_t)std::min(127, std::max(0, b)); d[2] = (uint8_t)std::min(127, std::max(0, c)); } };
    std::vector<Ev> ev; std::deque<std::vector<uint8_t>> sx;
    ysfx_slider_range_t rg[kNumSliders]{};
    std::atomic<double> echoVal[kNumSliders], echoT[kNumSliders], reported[kNumSliders];
    std::atomic<uint32_t> audioDirty{0};
    std::atomic<bool> panicNext{false};
    ysfx_real *vIn = nullptr, *vOut = nullptr, *vFull = nullptr;
    int ccChan = 0; uint32_t dsz = 0;
    FireLink fire;

    double toN(int i, double v) const { return std::min(1.0, std::max(0.0, (v - rg[i].min) / (rg[i].max - rg[i].min))); }
    double fromN(int i, double n) const { double st = rg[i].inc > 0 ? rg[i].inc : 1; double v = rg[i].min + n * (rg[i].max - rg[i].min); return std::min(rg[i].max, rg[i].min + std::round((v - rg[i].min) / st) * st); }
    void sync() { for (int i = 0; i < kNumSliders; ++i) reported[i] = ysfx_slider_get_value(fx, i), setParamNormalized(i, toN(i, ysfx_slider_get_value(fx, i))); }
    uint32_t dataSize() { if (!dsz) { std::lock_guard<std::mutex> g(mx); auto* s = ysfx_save_state(fx); dsz = (uint32_t)s->data_size; ysfx_state_free(s); } return dsz; }
    void freeEngine() { fire.want(false); fire.stop(); std::lock_guard<std::mutex> g(mx); if (fx) { ysfx_free(fx); fx = nullptr; } }
    void send(int ofs, const uint8_t* d, int n) { ysfx_midi_event_t e{0, (uint32_t)ofs, (uint32_t)n, d}; ysfx_send_midi(fx, &e); }

    void cycle(const ysfx_time_info_t& ti, uint32_t n, IEventList* out) {
        if (vIn) *vIn = fire.inOk; if (vOut) *vOut = fire.outOk;
        if (fire.justOpened.exchange(false) && vFull) *vFull = 1;
        ysfx_set_time_info(fx, &ti);
        ysfx_process_float(fx, nullptr, nullptr, 0, 0, n);
        sx.clear();
        ysfx_midi_event_t e;
        while (ysfx_receive_midi(fx, &e)) {
            if (e.bus > 0) {                                         // retour vers le Fire
                if (fire.outOk && e.size <= sizeof(SysexMsg::d)) { static thread_local SysexMsg m; m.n = (uint16_t)e.size; memcpy(m.d, e.data, e.size); fire.out.push(m); }
                continue;
            }
            if (!out || !e.size) continue;
            Event x{}; x.busIndex = 0; x.sampleOffset = (int32)std::min(e.offset, n - 1); x.flags = Event::kIsLive;
            int st = e.data[0] & 0xF0; int16 ch = e.data[0] & 15; int a = e.size > 1 ? e.data[1] : 0, b = e.size > 2 ? e.data[2] : 0;
            auto cc = [&](int num) { x.type = Event::kLegacyMIDICCOutEvent; x.midiCCOut.controlNumber = (uint8)num; x.midiCCOut.channel = (int8)ch; };
            if (st == 0x90 && b > 0) { x.type = Event::kNoteOnEvent; x.noteOn.channel = ch; x.noteOn.pitch = (int16)a; x.noteOn.velocity = b / 127.f; x.noteOn.noteId = -1; }
            else if (st == 0x80 || st == 0x90) { x.type = Event::kNoteOffEvent; x.noteOff.channel = ch; x.noteOff.pitch = (int16)a; x.noteOff.velocity = 0; x.noteOff.noteId = -1; }
            else if (st == 0xA0) { x.type = Event::kPolyPressureEvent; x.polyPressure.channel = ch; x.polyPressure.pitch = (int16)a; x.polyPressure.pressure = b / 127.f; x.polyPressure.noteId = -1; }
            else if (st == 0xB0) { cc(a); x.midiCCOut.value = (int8)b; }
            else if (st == 0xC0) { cc(kCtrlProgramChange); x.midiCCOut.value = (int8)a; }
            else if (st == 0xD0) { cc(kAfterTouch); x.midiCCOut.value = (int8)a; }
            else if (st == 0xE0) { cc(kPitchBend); x.midiCCOut.value = (int8)a; x.midiCCOut.value2 = (int8)b; }
            else continue;
            out->addEvent(x);
        }
    }
};

// ==================================================================== interface
class View : public CPluginView, public IPlugViewContentScaleSupport {
    FretChord* p; HWND hw = nullptr; std::vector<uint8_t> px; int W, H; bool busy = false; uint32_t btn = 0; int mx = -1, my = -1; float scale = 1;
public:
    explicit View(FretChord* o) : p(o) { p->addRef(); W = o->viewW ? o->viewW : kBaseW; H = o->viewH ? o->viewH : kBaseH; setRect(ViewRect(0, 0, W, H)); }
    ~View() override { destroy(); p->release(); }

    tresult PLUGIN_API isPlatformTypeSupported(FIDString t) SMTG_OVERRIDE { return t && !strcmp(t, kPlatformTypeHWND) ? kResultTrue : kResultFalse; }
    tresult PLUGIN_API attached(void* parent, FIDString t) SMTG_OVERRIDE {
        if (isPlatformTypeSupported(t) != kResultTrue) return kResultFalse;
        HINSTANCE hi = thisModule(); wchar_t cls[64]; swprintf(cls, 64, L"FretChordView_%p", (void*)hi);
        WNDCLASSEXW wc{}; wc.cbSize = sizeof wc; wc.style = CS_OWNDC; wc.lpfnWndProc = &proc; wc.hInstance = hi; wc.hCursor = LoadCursorW(nullptr, (LPCWSTR)IDC_ARROW); wc.lpszClassName = cls;
        RegisterClassExW(&wc);
        hw = CreateWindowExW(0, cls, L"FretChord", WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS, 0, 0, W, H, (HWND)parent, nullptr, hi, this);
        if (!hw) return kResultFalse;
        setup(); SetTimer(hw, 1, 33, nullptr);
        return CPluginView::attached(parent, t);
    }
    tresult PLUGIN_API removed() SMTG_OVERRIDE { destroy(); return CPluginView::removed(); }
    tresult PLUGIN_API canResize() SMTG_OVERRIDE { return kResultTrue; }
    tresult PLUGIN_API checkSizeConstraint(ViewRect* r) SMTG_OVERRIDE {
        int w = std::max<int>(r->getWidth(), 640), h = std::max<int>(r->getHeight(), 412);
        double k = std::min(w / (double)kBaseW, h / (double)kBaseH);
        r->right = r->left + (int)std::lround(kBaseW * k); r->bottom = r->top + (int)std::lround(kBaseH * k);
        return kResultTrue;
    }
    tresult PLUGIN_API onSize(ViewRect* r) SMTG_OVERRIDE {
        if (!r) return kInvalidArgument;
        CPluginView::onSize(r); W = std::max<int>(1, r->getWidth()); H = std::max<int>(1, r->getHeight()); p->viewW = W; p->viewH = H;
        if (hw) { SetWindowPos(hw, nullptr, 0, 0, W, H, SWP_NOZORDER | SWP_NOMOVE | SWP_NOACTIVATE); if (!busy) setup(); else resetup = true; }
        return kResultTrue;
    }
    tresult PLUGIN_API setContentScaleFactor(ScaleFactor f) SMTG_OVERRIDE {
        if (f <= 0 || f == scale) return kResultTrue;
        int w = (int)std::lround(W * f / scale), h = (int)std::lround(H * f / scale); scale = f;
        ViewRect r(0, 0, w, h);
        if (plugFrame && hw) plugFrame->resizeView(this, &r); else { W = w; H = h; setRect(r); }
        return kResultTrue;
    }
    DELEGATE_REFCOUNT(CPluginView)
    tresult PLUGIN_API queryInterface(const TUID iid, void** obj) SMTG_OVERRIDE { QUERY_INTERFACE(iid, obj, IPlugViewContentScaleSupport::iid, IPlugViewContentScaleSupport) return CPluginView::queryInterface(iid, obj); }

private:
    bool resetup = false;
    void destroy() { if (hw) { HWND h = hw; hw = nullptr; KillTimer(h, 1); if (btn && p->fx) { btn = 0; ysfx_gfx_update_mouse(p->fx, 0, -1, -1, 0, 0, 0); if (!busy) ysfx_gfx_run(p->fx); } SetWindowLongPtrW(h, GWLP_USERDATA, 0); DestroyWindow(h); } }
    void setup() {
        resetup = false; px.assign((size_t)W * H * 4, 0);
        ysfx_gfx_config_t g{}; g.user_data = this; g.pixel_width = W; g.pixel_height = H; g.pixels = px.data(); g.scale_factor = 1;
        g.show_menu = &menu; g.set_cursor = [](void*, int32_t) {}; g.get_drop_file = [](void*, int32_t) -> const char* { return nullptr; };
        ysfx_gfx_setup(p->fx, &g); frame();
    }
    void frame(double wheel = 0) {
        if (busy || !hw || !p->fx) return;
        busy = true; p->addRef(); addRef();
        p->uiIdle();
        double b[kNumSliders]; p->uiBusy = true; p->uiSnapshot(b);
        uint32_t mod = (GetKeyState(VK_SHIFT) < 0 ? ysfx_mod_shift : 0) | (GetKeyState(VK_CONTROL) < 0 ? ysfx_mod_ctrl : 0);
        ysfx_gfx_update_mouse(p->fx, mod, mx, my, btn, wheel, 0);
        ysfx_gfx_run(p->fx);
        p->uiPublish(b); p->uiBusy = false;
        busy = false;
        if (hw) { if (resetup) setup(); InvalidateRect(hw, nullptr, FALSE); }
        p->release(); release();
    }
    static int32_t menu(void* u, const char* spec, int32_t x, int32_t y) {
        if (spec[0] == '@') return openExternal(spec[1]);
        View* v = (View*)u; HMENU root = CreatePopupMenu(), m = root; std::vector<HMENU> up; std::string s(spec), it; int id = 0; size_t a = 0;
        for (;;) {
            size_t e = s.find('|', a); it = s.substr(a, e == s.npos ? s.npos : e - a);
            if (it.empty()) AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
            else { UINT f = MF_STRING; size_t k = 0; bool open = false, close = false;   // ">" ouvre un sous-menu, "<" le ferme, comme dans REAPER
                   for (; k < it.size() && (it[k] == '#' || it[k] == '!' || it[k] == '>' || it[k] == '<'); ++k) { if (it[k] == '#') f |= MF_GRAYED; else if (it[k] == '!') f |= MF_CHECKED; else (it[k] == '>' ? open : close) = true; }
                   std::wstring w; for (wchar_t c : wide(it.substr(k))) { w += c; if (c == L'&') w += c; }
                   if (open) { HMENU sub = CreatePopupMenu(); AppendMenuW(m, f | MF_POPUP, (UINT_PTR)sub, w.c_str()); up.push_back(m); m = sub; }
                   else AppendMenuW(m, f, (UINT_PTR)++id, w.c_str());
                   if (close && !up.empty()) { m = up.back(); up.pop_back(); } }
            if (e == s.npos) break; a = e + 1;
        }
        POINT pt{x, y}; ClientToScreen(v->hw, &pt);
        v->p->uiBusy = false;
        int r = (int)TrackPopupMenu(root, TPM_RETURNCMD | TPM_NONOTIFY | TPM_LEFTALIGN, pt.x, pt.y, 0, v->hw, nullptr);
        DestroyMenu(root); v->p->uiBusy = true; v->btn = 0; return r;
    }
    void mouse(LPARAM l) { mx = GET_X_LPARAM(l); my = GET_Y_LPARAM(l); }
    void press(uint32_t b, bool on, LPARAM l) {
        mouse(l);
        if (on) { if (!btn) SetCapture(hw); btn |= b; } else { btn &= ~b; if (!btn && GetCapture() == hw) ReleaseCapture(); }
        frame();                                                     // tout de suite : un clic bref ne se perd pas
    }
    static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
        if (m == WM_NCCREATE) SetWindowLongPtrW(h, GWLP_USERDATA, (LONG_PTR)((CREATESTRUCTW*)l)->lpCreateParams);
        View* v = (View*)GetWindowLongPtrW(h, GWLP_USERDATA);
        if (v) switch (m) {
            case WM_TIMER: v->frame(); return 0;
            case WM_ERASEBKGND: return 1;
            case WM_PAINT: {
                PAINTSTRUCT ps; HDC dc = BeginPaint(h, &ps); BITMAPINFO bi{}; bi.bmiHeader.biSize = sizeof bi.bmiHeader; bi.bmiHeader.biWidth = v->W; bi.bmiHeader.biHeight = -v->H; bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32; bi.bmiHeader.biCompression = BI_RGB;
                if (!v->px.empty()) SetDIBitsToDevice(dc, 0, 0, v->W, v->H, 0, 0, 0, v->H, v->px.data(), &bi, DIB_RGB_COLORS);
                EndPaint(h, &ps); return 0; }
            case WM_LBUTTONDOWN: case WM_LBUTTONDBLCLK: v->press(ysfx_button_left, true, l); return 0;
            case WM_LBUTTONUP: v->press(ysfx_button_left, false, l); return 0;
            case WM_RBUTTONDOWN: v->press(ysfx_button_right, true, l); return 0;
            case WM_RBUTTONUP: v->press(ysfx_button_right, false, l); return 0;
            case WM_MOUSEMOVE: v->mouse(l); return 0;
            case WM_MOUSEWHEEL: { POINT pt{GET_X_LPARAM(l), GET_Y_LPARAM(l)}; ScreenToClient(h, &pt); v->mx = pt.x; v->my = pt.y; v->frame(GET_WHEEL_DELTA_WPARAM(w) / 120.0); return 0; }
            case WM_CAPTURECHANGED: if ((HWND)l != h && v->btn) { v->btn = 0; v->frame(); } return 0;
        }
        return DefWindowProcW(h, m, w, l);
    }
};
IPlugView* PLUGIN_API FretChord::createView(FIDString name) { return name && !strcmp(name, ViewType::kEditor) && fx ? new View(this) : nullptr; }

BEGIN_FACTORY_DEF("DAFONK", "https://github.com/sebdafonk/Fretchord", "")
DEF_CLASS2(INLINE_UID_FROM_FUID(kUID), PClassInfo::kManyInstances, kVstAudioEffectClass, "FretChord", 0, "Instrument|Tools", "1.4.0", kVstVersionString, FretChord::createInstance)
END_FACTORY
