#include "game.h"

// 播放受击音效
void PlayHit() { PlaySoundA("hit.wav",NULL,SND_ASYNC|SND_NODEFAULT); }
// 播放点击音效
void PlayClick() { PlaySoundA("click.wav",NULL,SND_ASYNC|SND_NODEFAULT); }
