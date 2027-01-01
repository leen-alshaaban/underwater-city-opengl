#pragma once

#include <glm/glm.hpp>
#include <string>

enum class SoundZone {
    NONE,
    OCEAN,
    PINEAPPLE,   // بيت سبونج بوب (الأناناسة)
    PATRICK,     // بيت بسيط (الصخرة)
    SQUIDWARD,   // بيت شفيق (الصدفة)
    RESTAURANT,
    AMUSEMENT,
    HARBOR,
    ROCKET
};

// مدير الأصوات حسب المكان (المهمة المشتركة للطالب 5)
// يعمل بدون مكتبات خارجية على ويندوز باستخدام winmm (PlaySound)
class SoundManager {
public:
    void init(const std::string& soundsFolder = "./sounds/");
    void updateByPosition(const glm::vec3& camPos);
    void playRocketLaunch();
    void toggleMute();
    bool isMuted() const { return muted; }
    SoundZone getCurrentZone() const { return currentZone; }

private:
    std::string baseFolder = "./sounds/";
    SoundZone currentZone = SoundZone::NONE;
    bool muted = false;

    std::string getFileForZone(SoundZone z) const;
    std::string getZoneName(SoundZone z) const;
    bool fileExists(const std::string& path) const;
    void playLoop(const std::string& path);
    void stopAll();
};
