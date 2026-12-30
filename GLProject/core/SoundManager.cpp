#include "SoundManager.h"

#include <fstream>
#include <iostream>

#ifdef _WIN32
#include <windows.h>
#include <mmsystem.h>
#pragma comment(lib, "winmm.lib")
#endif

void SoundManager::init(const std::string& soundsFolder) {
    baseFolder = soundsFolder;
    currentZone = SoundZone::NONE;
    std::cout << "[Sound] Initialized (folder: " << baseFolder
              << " | Press N to Mute/Unmute)." << std::endl;
}

bool SoundManager::fileExists(const std::string& path) const {
    std::ifstream f(path.c_str(), std::ios::binary);
    return f.good();
}

std::string SoundManager::getFileForZone(SoundZone z) const {
    switch (z) {
        case SoundZone::PINEAPPLE:  return baseFolder + "pineapple.wav";
        case SoundZone::PATRICK:    return baseFolder + "patrick_rock.wav";
        case SoundZone::SQUIDWARD:  return baseFolder + "squidward_shell.wav";
        case SoundZone::RESTAURANT: return baseFolder + "restaurant.wav";
        case SoundZone::AMUSEMENT:  return baseFolder + "amusement.wav";
        case SoundZone::HARBOR:     return baseFolder + "harbor.wav";
        case SoundZone::ROCKET:     return baseFolder + "rocket_pad.wav";
        case SoundZone::OCEAN:
        default:                    return baseFolder + "ocean.wav";
    }
}

std::string SoundManager::getZoneName(SoundZone z) const {
    switch (z) {
        case SoundZone::PINEAPPLE:  return "Pineapple House (SpongeBob)";
        case SoundZone::PATRICK:    return "Rock House (Patrick)";
        case SoundZone::SQUIDWARD:  return "Shell House (Squidward)";
        case SoundZone::RESTAURANT: return "Restaurant Zone";
        case SoundZone::AMUSEMENT:  return "Amusement Zone";
        case SoundZone::HARBOR:     return "Harbor Zone";
        case SoundZone::ROCKET:     return "Rocket Launch Pad";
        case SoundZone::OCEAN:      return "Ocean Ambience";
        default:                    return "None";
    }
}

void SoundManager::playLoop(const std::string& path) {
#ifdef _WIN32
    if (muted) return;
    if (fileExists(path)) {
        PlaySoundA(path.c_str(), NULL, SND_FILENAME | SND_ASYNC | SND_LOOP | SND_NODEFAULT);
    }
#else
    (void)path;
#endif
}

void SoundManager::stopAll() {
#ifdef _WIN32
    PlaySoundA(NULL, NULL, 0);
#endif
}

void SoundManager::updateByPosition(const glm::vec3& camPos) {
    // مراكز المناطق في المدينة (الميناء والصاروخ الآن على الجهة المقابلة من الطريق z > 0)
    const glm::vec3 pineappleCenter(-18.0f, 0.0f, -13.0f);
    const glm::vec3 patrickCenter(-31.0f, 0.0f, -13.0f);
    const glm::vec3 squidwardCenter(-43.0f, 0.0f, -13.0f);
    const glm::vec3 restCenter(24.0f, 0.0f, -13.0f);
    const glm::vec3 amusementCenter(5.0f, 0.0f, -40.0f);
    const glm::vec3 harborCenter(-26.0f, 0.0f, -38.0f);
    const glm::vec3 rocketCenter(-42.0f, 0.0f, -38.0f);

    SoundZone detected = SoundZone::OCEAN;

    if (glm::distance(camPos, rocketCenter) < 13.0f) {
        detected = SoundZone::ROCKET;
    } else if (glm::distance(camPos, harborCenter) < 16.0f) {
        detected = SoundZone::HARBOR;
    } else if (glm::distance(camPos, amusementCenter) < 20.0f) {
        detected = SoundZone::AMUSEMENT;
    } else if (glm::distance(camPos, restCenter) < 17.0f) {
        detected = SoundZone::RESTAURANT;
    } else if (glm::distance(camPos, pineappleCenter) < 7.2f) {
        detected = SoundZone::PINEAPPLE;
    } else if (glm::distance(camPos, patrickCenter) < 7.2f) {
        detected = SoundZone::PATRICK;
    } else if (glm::distance(camPos, squidwardCenter) < 7.2f) {
        detected = SoundZone::SQUIDWARD;
    }

    if (detected != currentZone) {
        currentZone = detected;
        std::cout << "[Sound] Entered: " << getZoneName(currentZone) << std::endl;
        if (!muted) {
            playLoop(getFileForZone(currentZone));
        }
    }
}

void SoundManager::playRocketLaunch() {
    if (muted) return;
    std::string path = baseFolder + "rocket_launch.wav";
#ifdef _WIN32
    if (fileExists(path)) {
        PlaySoundA(path.c_str(), NULL, SND_FILENAME | SND_ASYNC | SND_NODEFAULT);
        std::cout << "[Sound] Playing: " << path << std::endl;
    } else {
        MessageBeep(MB_ICONINFORMATION);
        std::cout << "[Sound] Add ./sounds/rocket_launch.wav for custom rocket SFX." << std::endl;
    }
#else
    (void)path;
#endif
}

void SoundManager::toggleMute() {
    muted = !muted;
    if (muted) {
        stopAll();
        std::cout << "[Sound] Muted" << std::endl;
    } else {
        std::cout << "[Sound] Unmuted" << std::endl;
        playLoop(getFileForZone(currentZone));
    }
}
