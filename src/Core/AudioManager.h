#pragma once

#include <string>
#include <unordered_map>

class AudioManager {
private:
    static AudioManager* instance;

    struct Sound {
        std::string filepath;
        int soundId = -1;
        float volume = 1.0f;
        bool valid = false;
        bool paused = false;
        bool isAmbient = false;
    };

    std::unordered_map<std::string, Sound> soundCache;
    std::unordered_map<int, std::string> idToPath;
    int nextSoundId;

    // Dual independent MCI loop channels:
    //  - `bgm_loop`  for continuous global underwater ambient music
    //  - `zone_loop` for zone-specific loops (cooking, jellyfish buzz, submarine engine)
    // Plus `PlaySoundA(SND_ASYNC)` for non-interrupting one-shot SFX.
    int currentBgmId;
    int currentZoneLoopId;
    int currentSfxId;
    int ambientSoundId;
    float masterVolume;
    bool initialized;
    bool bgmOpen;
    bool zoneLoopOpen;

    AudioManager();
    void applyAliasVolume(const char* alias, float normalizedVolume);
    void openAndPlayAlias(const char* alias, bool& openFlag, const std::string& filepath, float volume);
    void stopAlias(const char* alias, bool& openFlag);
    static bool fileExists(const std::string& filepath);
    static std::string toShortPathIfPossible(const std::string& filepath);

public:
    AudioManager(const AudioManager&) = delete;
    AudioManager& operator=(const AudioManager&) = delete;

    static AudioManager* getInstance();
    ~AudioManager();

    void init();

    // Load sound from file (cached), return unique ID or -1 on failure
    int loadSound(const std::string& filepath);

    // Unified playback:
    //  - loop == true  -> routes ambient track to `bgm_loop`, zone tracks to `zone_loop`
    //  - loop == false -> routes to `PlaySoundA(SND_ASYNC)` (one-shot SFX)
    void playSound(int soundId, bool loop = false, float volume = 1.0f);

    // Global ambient music loop (`bgm_loop`)
    void playMusicLoop(const std::string& filepath, float volume = 0.55f);
    void stopMusic();

    // Zone-specific loop (`zone_loop`) that mixes simultaneously with `bgm_loop`
    void playZoneLoop(int soundId, float volume = 0.7f);
    void stopZoneLoop();

    // Explicit non-interrupting one-shot SFX (`PlaySoundA`)
    void playSFX(int soundId, float volume = 1.0f);
    void playSFXFile(const std::string& filepath, float volume = 1.0f);

    // Stop / pause / volume controls
    void stopSound(int soundId);
    void pauseSound(int soundId);
    void setSoundVolume(int soundId, float volume);

    // Start global ambient underwater sound loop
    void playAmbientLoop();

    // Master volume control [0.0, 1.0]
    void setMasterVolume(float volume);
    float getMasterVolume() const { return masterVolume; }

    void cleanup();
};
