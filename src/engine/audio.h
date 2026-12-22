#pragma once
/* ndsp audio: streamed BGM (romfs music_*.pcm, 22050Hz mono
 * PCM16, looped) + one-shot SFX (sfx_*.pcm) on channels 1..4.
 * Host preview: no-op. Any failure leaves the game silent.
 * Per-location BGM: music_town0..2.pcm (洛阳/成都/建业) and
 * music_dun0..5.pcm (黄巾寨/虎牢关/长坂坡/赤壁水寨/定军山/五丈原);
 * MUS_TOWN/MUS_FIELD/MUS_BOSS are the legacy tracks, kept as
 * fallbacks if a per-location file is missing. */
enum{SFX_ATK,SFX_HIT,SFX_CRIT,SFX_CAST,SFX_HEAL,SFX_THUNDER,
 SFX_HURT,SFX_PICKUP,SFX_COIN,SFX_UI,
 SFX_BOSS,SFX_LEVEL,SFX_DEATH,SFX_ENHANCE,SFX_N};
enum{MUS_TOWN,MUS_FIELD,MUS_BOSS,
 MUS_TOWN0,MUS_TOWN1,MUS_TOWN2,
 MUS_DUN0,MUS_DUN1,MUS_DUN2,MUS_DUN3,MUS_DUN4,MUS_DUN5,
 MUS_N};
/* clamped per-location track selectors (town_id 0..2, dungeon_id 0..5) */
#define MUS_TOWN_ID(id) (MUS_TOWN0+((id)<0?0:((id)>2?2:(id))))
#define MUS_DUN_ID(id) (MUS_DUN0+((id)<0?0:((id)>5?5:(id))))
void audio_init(void);
void audio_exit(void);
void music_play(int track);
void audio_update(void);
void sfx_play(int id);
void sfx_play_rate(int id,int rate_pct);
