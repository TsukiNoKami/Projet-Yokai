#pragma once

struct Game;

enum class SoundEvent { Damage, LevelUp, Boss, Menu, Kingdom, Orochi, Count };

void initializeAudio();
void destroyAudio();
void playShootSound();
void playImpactSound();
void playEventSound(SoundEvent event);
void updateMusic(const Game& game);