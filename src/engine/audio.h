#pragma once
/* ndsp audio: streamed BGM (romfs music_*.pcm, 22050Hz mono
 * PCM16, looped) + one-shot SFX (sfx_*.pcm) on channels 1..4.
 * Host preview: no-op. Any failure leaves the game silent. */
enum{SFX_ATK,SFX_HIT,SFX_CRIT,SFX_CAST,SFX_HEAL,SFX_THUNDER,
 SFX_HURT,SFX_PICKUP,SFX_COIN,SFX_UI,
 SFX_BOSS,SFX_LEVEL,SFX_DEATH,SFX_ENHANCE,SFX_N};
enum{MUS_TOWN,MUS_FIELD,MUS_BOSS};
void audio_init(void);
void audio_exit(void);
void music_play(int track);
void audio_update(void);
void sfx_play(int id);
void sfx_play_rate(int id,int rate_pct);
