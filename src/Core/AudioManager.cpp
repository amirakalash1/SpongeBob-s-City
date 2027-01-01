#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <mmsystem.h>

#pragma comment(lib, "winmm.lib")

#include "AudioManager.h"
#include "Logger.h"
#include "MathTypes.h"

#include <fstream>

namespace {

    bool audioFileExists(const std::string& path) {
        std::ifstream file(path.c_str(), std::ios::binary);
        return file.good();
    }

    // Automatically locates audio files whether `assets/` is in project root, parent dir, or `src/`
    std::string resolveAudioPath(const std::string& filepath) {
        if (audioFileExists(filepath)) {
            return filepath;
        }

        const std::string relPrefixes[] = {
            "../",
            "../../",
            "src/",
            "../src/"
        };
        for (const std::string& prefix : relPrefixes) {
            std::string candidate = prefix + filepath;
            if (audioFileExists(candidate)) {
                return candidate;
            }
        }

        // Fallback: extract filename and search standard assets/audio locations
        size_t slashPos = filepath.find_last_of("/\\");
        std::string fileName = (slashPos == std::string::npos) ? filepath : filepath.substr(slashPos + 1);
        const std::string audioDirs[] = {
            "assets/audio/",
            "../assets/audio/",
            "../../assets/audio/",
            "src/assets/audio/",
            "../src/assets/audio/"
        };
        for (const std::string& dir : audioDirs) {
            std::string candidate = dir + fileName;
            if (audioFileExists(candidate)) {
                return candidate;
            }
        }

        return filepath;
    }

} // namespace

AudioManager* AudioManager::instance = nullptr;

static constexpr const char* BGM_ALIAS = "bgm_loop";
static constexpr const char* ZONE_ALIAS = "zone_loop";

AudioManager::AudioManager()
    : nextSoundId(1),
    currentBgmId(-1),
    currentZoneLoopId(-1),
    currentSfxId(-1),
    ambientSoundId(-1),
    masterVolume(0.8f),
    initialized(false),
    bgmOpen(false),
    zoneLoopOpen(false) {
}

AudioManager::~AudioManager() {
    cleanup();
}

AudioManager* AudioManager::getInstance() {
    if (!instance) {
        instance = new AudioManager();
    }
    return instance;
}

bool AudioManager::fileExists(const std::string& filepath) {
    return audioFileExists(filepath);
}

std::string AudioManager::toShortPathIfPossible(const std::string& filepath) {
    char shortBuf[MAX_PATH] = {};
    DWORD len = GetShortPathNameA(filepath.c_str(), shortBuf, MAX_PATH);
    if (len > 0 && len < MAX_PATH) {
        return std::string(shortBuf);
    }
    return filepath;
}

void AudioManager::init() {
    initialized = true;
    bgmOpen = false;
    zoneLoopOpen = false;
    Logger::logInfo("AudioManager initialized (dual MCI loops: bgm_loop + zone_loop, PlaySoundA SFX)");
}

int AudioManager::loadSound(const std::string& filepath) {
    auto it = soundCache.find(filepath);
    if (it != soundCache.end()) {
        return it->second.soundId;
    }

    std::string resolvedPath = resolveAudioPath(filepath);
    if (!fileExists(resolvedPath)) {
        Logger::logWarning("Audio file not found: " + filepath + " (continuing without it)");
        return -1;
    }

    Sound sound;
    sound.filepath = resolvedPath;
    sound.soundId = nextSoundId++;
    sound.volume = 1.0f;
    sound.valid = true;
    sound.paused = false;
    sound.isAmbient = false;

    soundCache[filepath] = sound;
    idToPath[sound.soundId] = filepath;

    Logger::logInfo("Loaded audio: " + resolvedPath + " (id=" + std::to_string(sound.soundId) + ")");
    return sound.soundId;
}

void AudioManager::openAndPlayAlias(const char* alias, bool& openFlag,
    const std::string& filepath, float volume) {
    std::string resolvedPath = resolveAudioPath(filepath);
    if (!fileExists(resolvedPath)) {
        Logger::logWarning("Looping audio file not found: " + filepath);
        return;
    }

    stopAlias(alias, openFlag);

    std::string safePath = toShortPathIfPossible(resolvedPath);

    // Use `type mpegvideo` first so BOTH .mp3 and .wav support `play ... repeat` and `setaudio volume`
    std::string openCmd = std::string("open \"") + safePath + "\" type mpegvideo alias " + alias;
    MCIERROR err = mciSendStringA(openCmd.c_str(), nullptr, 0, nullptr);
    if (err != 0) {
        // Fallback to default MCI device if mpegvideo driver declines the format
        openCmd = std::string("open \"") + safePath + "\" alias " + alias;
        err = mciSendStringA(openCmd.c_str(), nullptr, 0, nullptr);
    }

    if (err != 0) {
        char errText[256] = {};
        mciGetErrorStringA(err, errText, sizeof(errText));
        Logger::logWarning(std::string("MCI open failed for '") + resolvedPath + "' (" + alias + "): " + errText);
        return;
    }

    openFlag = true;
    applyAliasVolume(alias, volume * masterVolume);

    std::string playRepeatCmd = std::string("play ") + alias + " repeat";
    err = mciSendStringA(playRepeatCmd.c_str(), nullptr, 0, nullptr);
    if (err != 0) {
        std::string playCmd = std::string("play ") + alias;
        mciSendStringA(playCmd.c_str(), nullptr, 0, nullptr);
    }

    Logger::logInfo(std::string("Playing looping audio on ") + alias + ": " + resolvedPath);
}

void AudioManager::stopAlias(const char* alias, bool& openFlag) {
    if (openFlag) {
        std::string stopCmd = std::string("stop ") + alias;
        std::string closeCmd = std::string("close ") + alias;
        mciSendStringA(stopCmd.c_str(), nullptr, 0, nullptr);
        mciSendStringA(closeCmd.c_str(), nullptr, 0, nullptr);
        openFlag = false;
    }
}

void AudioManager::applyAliasVolume(const char* alias, float normalizedVolume) {
    int mciVol = static_cast<int>(Math::clamp(normalizedVolume, 0.0f, 1.0f) * 1000.0f);
    std::string cmd = std::string("setaudio ") + alias + " volume to " + std::to_string(mciVol);
    mciSendStringA(cmd.c_str(), nullptr, 0, nullptr);
}

void AudioManager::playMusicLoop(const std::string& filepath, float volume) {
    if (!initialized) {
        init();
    }
    openAndPlayAlias(BGM_ALIAS, bgmOpen, filepath, volume);
}

void AudioManager::stopMusic() {
    stopAlias(BGM_ALIAS, bgmOpen);
    currentBgmId = -1;
}

void AudioManager::playZoneLoop(int soundId, float volume) {
    if (!initialized || soundId < 0) {
        return;
    }
    auto pathIt = idToPath.find(soundId);
    if (pathIt == idToPath.end()) {
        return;
    }

    Sound& sound = soundCache[pathIt->second];
    if (!sound.valid) {
        return;
    }

    sound.volume = Math::clamp(volume, 0.0f, 1.0f);
    sound.paused = false;

    // If same zone track is already open, just update its volume seamlessly
    if (currentZoneLoopId == soundId && zoneLoopOpen) {
        applyAliasVolume(ZONE_ALIAS, sound.volume * masterVolume);
        return;
    }

    currentZoneLoopId = soundId;
    openAndPlayAlias(ZONE_ALIAS, zoneLoopOpen, sound.filepath, sound.volume);
}

void AudioManager::stopZoneLoop() {
    stopAlias(ZONE_ALIAS, zoneLoopOpen);
    currentZoneLoopId = -1;
}

void AudioManager::playSFX(int soundId, float volume) {
    if (!initialized || soundId < 0) {
        return;
    }

    auto pathIt = idToPath.find(soundId);
    if (pathIt == idToPath.end()) {
        return;
    }

    Sound& sound = soundCache[pathIt->second];
    if (!sound.valid) {
        return;
    }

    sound.volume = Math::clamp(volume, 0.0f, 1.0f);
    sound.paused = false;

    // PlaySoundA runs independently from both bgm_loop and zone_loop MCI channels (requires .wav)
    PlaySoundA(sound.filepath.c_str(), nullptr, SND_FILENAME | SND_ASYNC | SND_NODEFAULT);
    currentSfxId = soundId;
}

void AudioManager::playSFXFile(const std::string& filepath, float volume) {
    int id = loadSound(filepath);
    if (id >= 0) {
        playSFX(id, volume);
    }
}

void AudioManager::playSound(int soundId, bool loop, float volume) {
    if (!initialized || soundId < 0) {
        return;
    }

    auto pathIt = idToPath.find(soundId);
    if (pathIt == idToPath.end()) {
        Logger::logWarning("AudioManager::playSound: invalid sound ID " + std::to_string(soundId));
        return;
    }

    Sound& sound = soundCache[pathIt->second];
    if (!sound.valid) {
        return;
    }

    sound.volume = Math::clamp(volume, 0.0f, 1.0f);
    sound.paused = false;

    if (loop) {
        if (soundId == ambientSoundId || sound.isAmbient) {
            currentBgmId = soundId;
            playMusicLoop(sound.filepath, sound.volume);
        }
        else {
            // Mix zone loop on independent `zone_loop` channel without stopping `bgm_loop`
            playZoneLoop(soundId, sound.volume);
        }
    }
    else {
        playSFX(soundId, sound.volume);
    }
}

void AudioManager::stopSound(int soundId) {
    if (soundId < 0) {
        stopMusic();
        stopZoneLoop();
        PlaySoundA(nullptr, nullptr, 0);
        currentSfxId = -1;
        return;
    }

    if (currentBgmId == soundId) {
        stopMusic();
    }
    if (currentZoneLoopId == soundId) {
        stopZoneLoop();
    }
    if (currentSfxId == soundId) {
        PlaySoundA(nullptr, nullptr, 0);
        currentSfxId = -1;
    }
}

void AudioManager::pauseSound(int soundId) {
    auto pathIt = idToPath.find(soundId);
    if (pathIt == idToPath.end()) {
        return;
    }
    Sound& sound = soundCache[pathIt->second];
    sound.paused = true;

    if (currentBgmId == soundId && bgmOpen) {
        mciSendStringA((std::string("pause ") + BGM_ALIAS).c_str(), nullptr, 0, nullptr);
    }
    else if (currentZoneLoopId == soundId && zoneLoopOpen) {
        mciSendStringA((std::string("pause ") + ZONE_ALIAS).c_str(), nullptr, 0, nullptr);
    }
    else if (currentSfxId == soundId) {
        PlaySoundA(nullptr, nullptr, 0);
        currentSfxId = -1;
    }
}

void AudioManager::setSoundVolume(int soundId, float volume) {
    auto pathIt = idToPath.find(soundId);
    if (pathIt == idToPath.end()) {
        return;
    }
    Sound& sound = soundCache[pathIt->second];
    sound.volume = Math::clamp(volume, 0.0f, 1.0f);

    if (currentBgmId == soundId && bgmOpen) {
        applyAliasVolume(BGM_ALIAS, sound.volume * masterVolume);
    }
    else if (currentZoneLoopId == soundId && zoneLoopOpen) {
        applyAliasVolume(ZONE_ALIAS, sound.volume * masterVolume);
    }
}

void AudioManager::playAmbientLoop() {
    if (!initialized) {
        init();
    }
    if (ambientSoundId < 0) {
        ambientSoundId = loadSound("assets/audio/ambient_underwater.mp3");
        if (ambientSoundId < 0) {
            ambientSoundId = loadSound("assets/audio/ambient_underwater.wav");
        }
    }
    if (ambientSoundId >= 0) {
        auto pathIt = idToPath.find(ambientSoundId);
        if (pathIt != idToPath.end()) {
            soundCache[pathIt->second].isAmbient = true;
        }
        currentBgmId = ambientSoundId;
        playSound(ambientSoundId, true, 0.55f);
    }
    else {
        Logger::logInfo("No ambient underwater audio file present; continuing silently.");
    }
}

void AudioManager::setMasterVolume(float volume) {
    masterVolume = Math::clamp(volume, 0.0f, 1.0f);

    if (bgmOpen) {
        float vol = masterVolume;
        if (currentBgmId >= 0) {
            auto it = idToPath.find(currentBgmId);
            if (it != idToPath.end()) vol = soundCache[it->second].volume * masterVolume;
        }
        applyAliasVolume(BGM_ALIAS, vol);
    }
    if (zoneLoopOpen) {
        float vol = masterVolume;
        if (currentZoneLoopId >= 0) {
            auto it = idToPath.find(currentZoneLoopId);
            if (it != idToPath.end()) vol = soundCache[it->second].volume * masterVolume;
        }
        applyAliasVolume(ZONE_ALIAS, vol);
    }
}

void AudioManager::cleanup() {
    stopMusic();
    stopZoneLoop();
    PlaySoundA(nullptr, nullptr, 0);
    soundCache.clear();
    idToPath.clear();
    currentBgmId = -1;
    currentZoneLoopId = -1;
    currentSfxId = -1;
    ambientSoundId = -1;
    initialized = false;
}