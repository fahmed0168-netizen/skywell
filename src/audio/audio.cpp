#include "audio.h"
#include "../core/log.h"
#include <cstdio>
#include <cstring>
#include <cmath>
#include <cstdlib>

namespace sky {

// Provided by the generated src/assets_audio.cpp: the recordings themselves, embedded in the exe
// so the shipped file is a single double-clickable program with nothing to install beside it.
extern const unsigned char* const kAudioData[];
extern const unsigned kAudioSize[];
extern const char* const kAudioName[];
extern const int kAudioCount;

namespace {

// A plain 16-bit PCM WAV reader working on a memory blob. The recordings are converted to mono
// 44.1 kHz 16-bit before they are embedded, so nothing else has to be handled here.
bool readWavMem(const unsigned char* data, unsigned size, SoundClip& out, const char* name){
  if(!data || size < 44) return false;
  if(memcmp(data, "RIFF", 4) != 0 || memcmp(data + 8, "WAVE", 4) != 0) return false;
  unsigned p = 12;
  int channels = 0, rate = 0, bits = 0;
  std::vector<int16_t> pcm;
  while(p + 8 <= size){
    const unsigned char* cid = data + p;
    uint32_t csz = 0;
    memcpy(&csz, data + p + 4, 4);
    p += 8;
    if(p + csz > size && memcmp(cid, "data", 4) == 0){
      csz = size - p;                 // a truncated final chunk: take what is there
    }
    if(memcmp(cid, "fmt ", 4) == 0 && csz >= 16){
      uint16_t ch = 0, bps = 0; uint32_t sr = 0;
      memcpy(&ch, data + p + 2, 2);
      memcpy(&sr, data + p + 4, 4);
      memcpy(&bps, data + p + 14, 2);
      channels = ch; rate = (int)sr; bits = bps;
    } else if(memcmp(cid, "data", 4) == 0){
      if(bits == 16 && channels >= 1){
        size_t frames = csz / (size_t)(channels * 2);
        const unsigned char* s = data + p;
        pcm.resize(frames);
        for(size_t i = 0; i < frames; ++i){
          int acc = 0;
          for(int c = 0; c < channels; ++c){
            int16_t v = 0;
            memcpy(&v, s + (i * (size_t)channels + (size_t)c) * 2, 2);
            acc += v;
          }
          pcm[i] = (int16_t)(acc / channels);
        }
      }
    }
    p += csz + (csz & 1);
  }
  if(pcm.empty()) return false;
  out.pcm = std::move(pcm);
  out.rate = rate ? rate : 44100;
  out.name = name ? name : "";
  out.loaded = true;
  return true;
}

} // namespace

const SoundClip* Audio::clip(Sfx s) const {
  size_t i = (size_t)s;
  if(i >= clips_.size() || !clips_[i].loaded) return nullptr;
  return &clips_[i];
}

int Audio::loadedCount() const {
  int n = 0;
  for(const auto& c : clips_) if(c.loaded) ++n;
  if(ambLoaded_) ++n;
  return n;
}

int Audio::activeVoices() const {
  int n = 0;
  for(const auto& v : voices_) if(v.active) ++n;
  return n;
}

bool Audio::init(){
  clips_.assign((size_t)Sfx::Count, SoundClip());
  int loaded = 0;
  for(int i = 0; i < kAudioCount; ++i){
    SoundClip c;
    if(readWavMem(kAudioData[i], kAudioSize[i], c, kAudioName[i])){
      if(strcmp(kAudioName[i], "ambience") == 0){
        amb_ = c;
        ambLoaded_ = true;
        logLine("[audio] loaded loop %s: %.2f s at %d Hz", kAudioName[i],
                (double)c.pcm.size() / (double)c.rate, c.rate);
      } else if(i < (int)Sfx::Count){
        clips_[(size_t)i] = c;
        logLine("[audio] loaded %s: %d frames at %d Hz", kAudioName[i], (int)c.pcm.size(), c.rate);
      }
      ++loaded;
    } else {
      logLine("[audio] MISSING %s (nothing is synthesised in its place)", kAudioName[i]);
    }
  }
  logLine("[audio] %d recording(s) embedded in the exe", loaded);
  return loaded > 0;
}

void Audio::shutdown(){
  stopLoops();
  clips_.clear();
  amb_ = SoundClip();
  ambLoaded_ = false;
}

void Audio::startVoice(const SoundClip* c, float gain, bool loop){
  if(!c || !c->loaded) return;
  for(auto& v : voices_){
    if(!v.active){
      v.clip = c; v.pos = 0; v.gain = gain; v.loop = loop; v.active = true;
      return;
    }
  }
  // no free voice: steal the quietest one
  int best = 0;
  for(int i = 1; i < 16; ++i) if(voices_[i].gain < voices_[best].gain) best = i;
  Voice& v = voices_[best];
  v.clip = c; v.pos = 0; v.gain = gain; v.loop = loop; v.active = true;
}

void Audio::play(Sfx s, float gain){
  const SoundClip* c = clip(s);
  if(!c) return;
  startVoice(c, gain * master_, false);
}

void Audio::startAmbience(float gain){
  if(!ambLoaded_) return;
  for(auto& v : voices_) if(v.loop) v.active = false;
  startVoice(&amb_, gain * master_, true);
}

void Audio::stopLoops(){
  for(auto& v : voices_) if(v.loop) v.active = false;
}

void Audio::mix(int16_t* out, int frames){
  for(int i = 0; i < frames; ++i) out[i] = 0;
  for(auto& v : voices_){
    if(!v.active || !v.clip) continue;
    const std::vector<int16_t>& p = v.clip->pcm;
    for(int i = 0; i < frames; ++i){
      if(v.pos >= (int)p.size()){
        if(v.loop){ v.pos = 0; }
        else { v.active = false; break; }
      }
      int s = out[i] + (int)(p[(size_t)v.pos] * v.gain);
      if(s > 32767) s = 32767;
      if(s < -32768) s = -32768;
      out[i] = (int16_t)s;
      ++v.pos;
    }
  }
  framesMixed_ += frames;
}

} // namespace sky
