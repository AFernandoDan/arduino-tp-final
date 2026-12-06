#include "sonido.h"

static const int CONFIG_BUZZER_PIN = 25;

struct SoundNote { uint16_t frequency, duration; };
struct SoundPattern { const SoundNote *notes; uint8_t count, priority; };

static const SoundNote sndNav[] = {{1800, 35}};
static const SoundNote sndConfirm[] = {{1900, 45}, {2400, 55}};
static const SoundNote sndBack[] = {{1700, 45}, {1200, 55}};
static const SoundNote sndPause[] = {{1400, 65}, {950, 80}};
static const SoundNote sndResume[] = {{950, 65}, {1500, 80}};
static const SoundNote sndImpact[] = {{2700, 40}};
static const SoundNote sndResist2[] = {{1800, 70}};
static const SoundNote sndResist3[] = {{1400, 70}};
static const SoundNote sndIndestructible[] = {{1000, 45}, {1200, 45}};
static const SoundNote sndReward[] = {{2200, 45}, {2700, 45}};
static const SoundNote sndExplosion[] = {{700, 80}, {450, 100}};
static const SoundNote sndPositive[] = {{1700, 55}, {2400, 70}};
static const SoundNote sndNegative[] = {{2000, 55}, {1100, 70}};
static const SoundNote sndCatch[] = {{1500, 45}, {1100, 60}};
static const SoundNote sndRelease[] = {{1300, 40}, {2000, 50}};
static const SoundNote sndLaser[] = {{3000, 35}};
static const SoundNote sndLifeGain[] = {{1800, 70}, {2400, 70}, {3000, 100}};
static const SoundNote sndLifeLoss[] = {{900, 90}, {650, 120}, {450, 150}};
static const SoundNote sndStart[] = {{1300, 80}, {1700, 80}, {2200, 110}};
static const SoundNote sndLevel[] = {{1600, 70}, {2100, 70}, {2600, 100}};
static const SoundNote sndWin[] = {{1600, 100}, {2000, 100}, {2500, 100}, {3200, 180}};
static const SoundNote sndLose[] = {{1600, 120}, {1200, 120}, {800, 120}, {500, 180}};
#define SOUND_PATTERN(name, priority) { name, (uint8_t)(sizeof(name) / sizeof(name[0])), priority }
static const SoundPattern SOUND_PATTERNS[] = {
  SOUND_PATTERN(sndNav, 1), SOUND_PATTERN(sndConfirm, 1), SOUND_PATTERN(sndBack, 1),
  SOUND_PATTERN(sndPause, 2), SOUND_PATTERN(sndResume, 2), SOUND_PATTERN(sndImpact, 1),
  SOUND_PATTERN(sndResist2, 1), SOUND_PATTERN(sndResist3, 1), SOUND_PATTERN(sndIndestructible, 1),
  SOUND_PATTERN(sndReward, 1), SOUND_PATTERN(sndExplosion, 3), SOUND_PATTERN(sndPositive, 2),
  SOUND_PATTERN(sndNegative, 2), SOUND_PATTERN(sndCatch, 2), SOUND_PATTERN(sndRelease, 2),
  SOUND_PATTERN(sndLaser, 2), SOUND_PATTERN(sndLifeGain, 4), SOUND_PATTERN(sndLifeLoss, 4),
  SOUND_PATTERN(sndStart, 2), SOUND_PATTERN(sndLevel, 3), SOUND_PATTERN(sndWin, 5), SOUND_PATTERN(sndLose, 5)
};
static const SoundPattern *activeSound = nullptr;
static uint8_t soundNoteIndex = 0;
static unsigned long soundNoteStarted = 0;

void buzzerInit() {
  pinMode(CONFIG_BUZZER_PIN, OUTPUT);
  digitalWrite(CONFIG_BUZZER_PIN, LOW);
}

void playSound(SoundEvent event) {
  const SoundPattern &pattern = SOUND_PATTERNS[event];
  if (activeSound && pattern.priority < activeSound->priority) return;
  activeSound = &pattern;
  soundNoteIndex = 0;
  soundNoteStarted = millis();
  tone(CONFIG_BUZZER_PIN, pattern.notes[0].frequency);
}

void updateSound() {
  if (!activeSound || millis() - soundNoteStarted < activeSound->notes[soundNoteIndex].duration) return;
  soundNoteIndex++;
  if (soundNoteIndex >= activeSound->count) {
    noTone(CONFIG_BUZZER_PIN);
    activeSound = nullptr;
  } else {
    soundNoteStarted = millis();
    tone(CONFIG_BUZZER_PIN, activeSound->notes[soundNoteIndex].frequency);
  }
}

void stopSound() {
  noTone(CONFIG_BUZZER_PIN);
  activeSound = nullptr;
}

void buzzerImpact() { playSound(SOUND_IMPACT); }
