#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace sky {

// Every sound in this build is a real recording that ships inside the exe. There is no
// synthesis anywhere: a sound that is missing from the embedded set is a missing sound, not a
// generated stand-in.
enum class Sfx : int {
  UiClick = 0,
  Kick,
  Flip,
  Land,
  Die,
  Best,
  Count
};

struct SoundClip {
  std::string name;
  std::vector<int16_t> pcm;      // mono, 44100 Hz, 16-bit
  int rate = 44100;
  bool loaded = false;
};

struct Voice {
  const SoundClip* clip = nullptr;
  int pos = 0;
  float gain = 1.0f;
  bool loop = false;
  bool active = false;
};

// A small software mixer. The platform backend owns the device and calls mix() from its audio
// callback or its buffer thread; nothing here touches an OS audio API.
class Audio {
public:
  bool init();                        // loads every embedded clip, logs what it got
  void shutdown();

  void play(Sfx s, float gain = 1.0f);
  void setMaster(float v){ master_ = v; }
  float master() const { return master_; }
  void startAmbience(float gain);
  void stopLoops();
  void mix(int16_t* out, int frames); // mono 44100

  bool enabled() const { return !clips_.empty(); }
  int  loadedCount() const;
  long framesMixed() const { return framesMixed_; }
  int  activeVoices() const;
  const SoundClip* clip(Sfx s) const;
  const SoundClip* ambience() const { return ambLoaded_ ? &amb_ : nullptr; }
  bool ambienceLoaded() const { return ambLoaded_; }

private:
  std::vector<SoundClip> clips_;      // indexed by Sfx
  SoundClip amb_;
  bool ambLoaded_ = false;
  Voice voices_[16];
  float master_ = 1.0f;
  long framesMixed_ = 0;
  void startVoice(const SoundClip* c, float gain, bool loop);
};

} // namespace sky
