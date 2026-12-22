/* Adapted from the proven old-slice ndsp code (same PCM format
 * and channel layout), restructured as an engine module. */
#include "audio.h"
#include "assets.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifndef HOST_PREVIEW
#include <3ds.h>
static int audio_ok=0;
static ndspWaveBuf wave_buf[2];
static s16 *audio_buf=NULL;
static FILE *mus_file=NULL;
static int mus_track=-1;
#define AUDIO_CHUNK 16384
/* indexed by the MUS_* enum; legacy tracks double as fallbacks */
static const char *track_names[MUS_N]={"town","field","boss",
 "town0","town1","town2",
 "dun0","dun1","dun2","dun3","dun4","dun5"};
static const int track_fallback[MUS_N]={MUS_TOWN,MUS_FIELD,MUS_BOSS,
 MUS_TOWN,MUS_TOWN,MUS_TOWN,
 MUS_BOSS,MUS_BOSS,MUS_BOSS,MUS_BOSS,MUS_BOSS,MUS_BOSS};
static const char *sfx_names[SFX_N]={"atk","hit","crit","cast","heal",
 "thunder","hurt","pickup","coin","ui","boss",
 "level","death","enhance"};
static s16 *sfx_data[SFX_N];
static int sfx_len[SFX_N];
static ndspWaveBuf sfx_buf[4];
static int sfx_ch=0;

static void fill_chunk(int i){
 size_t got=fread((char*)audio_buf+i*AUDIO_CHUNK,1,AUDIO_CHUNK,mus_file);
 if(got<(size_t)AUDIO_CHUNK){
  fseek(mus_file,0,SEEK_SET);
  size_t g2=fread((char*)audio_buf+i*AUDIO_CHUNK+got,1,AUDIO_CHUNK-got,mus_file);
  if(got+g2<(size_t)AUDIO_CHUNK)
   memset((char*)audio_buf+i*AUDIO_CHUNK+got+g2,0,AUDIO_CHUNK-got-g2);}
 DSP_FlushDataCache((char*)audio_buf+i*AUDIO_CHUNK,AUDIO_CHUNK);
 wave_buf[i].data_vaddr=(char*)audio_buf+i*AUDIO_CHUNK;
 wave_buf[i].nsamples=AUDIO_CHUNK/2;
 ndspChnWaveBufAdd(0,&wave_buf[i]);}

void audio_init(void){
 audio_ok=(ndspInit()==0);
 if(!audio_ok)return;
 ndspChnReset(0);ndspChnSetInterp(0,NDSP_INTERP_LINEAR);
 ndspChnSetRate(0,22050);ndspChnSetFormat(0,NDSP_FORMAT_MONO_PCM16);
 audio_buf=linearAlloc(AUDIO_CHUNK*2);
 if(!audio_buf){audio_ok=0;return;}
 float mix[12]={0};mix[0]=mix[1]=0.85f;ndspChnSetMix(0,mix);
 for(int i=0;i<SFX_N;i++){char path[64];
  snprintf(path,sizeof(path),"romfs:/sfx_%s.pcm",sfx_names[i]);
  void *buf=NULL;int n=assets_load_file(path,&buf,512*1024);
  if(!n||!buf)continue;
  sfx_data[i]=linearAlloc(n);
  if(sfx_data[i]){memcpy(sfx_data[i],buf,n);
   DSP_FlushDataCache(sfx_data[i],n);sfx_len[i]=n/2;}
  free(buf);}}
void audio_exit(void){if(audio_ok)ndspExit();audio_ok=0;}
static FILE *open_track(int track){
 char path[64];
 snprintf(path,sizeof(path),"romfs:/music_%s.pcm",track_names[track]);
 FILE *f=fopen(path,"rb");
 if(!f)return NULL;
 unsigned char probe;
 if(fread(&probe,1,1,f)!=1){fclose(f);return NULL;}
 fseek(f,0,SEEK_SET);
 return f;}
void music_play(int track){
 if(track<0||track>=MUS_N)track=MUS_TOWN;
 if(!audio_ok||track==mus_track)return;
 mus_track=track;
 if(mus_file){fclose(mus_file);mus_file=NULL;}
 ndspChnReset(0);ndspChnSetInterp(0,NDSP_INTERP_LINEAR);
 ndspChnSetRate(0,22050);ndspChnSetFormat(0,NDSP_FORMAT_MONO_PCM16);
 float mix[12]={0};mix[0]=mix[1]=0.85f;ndspChnSetMix(0,mix);
 mus_file=open_track(track);
 if(!mus_file&&track_fallback[track]!=track)
  mus_file=open_track(track_fallback[track]); /* per-location file missing */
 if(!mus_file)return;
 fill_chunk(0);fill_chunk(1);}
void audio_update(void){
 if(!audio_ok||!mus_file)return;
 for(int i=0;i<2;i++)
  if(wave_buf[i].status==NDSP_WBUF_DONE)fill_chunk(i);}
void sfx_play_rate(int id,int rate_pct){
 if(!audio_ok||id<0||id>=SFX_N||!sfx_data[id])return;
 int ch=1+(sfx_ch++%4);
 ndspChnReset(ch);ndspChnSetInterp(ch,NDSP_INTERP_LINEAR);
 ndspChnSetRate(ch,22050.0f*rate_pct/100.0f);
 ndspChnSetFormat(ch,NDSP_FORMAT_MONO_PCM16);
 float mix[12]={0};mix[0]=mix[1]=0.9f;ndspChnSetMix(ch,mix);
 memset(&sfx_buf[ch-1],0,sizeof(ndspWaveBuf));
 sfx_buf[ch-1].data_vaddr=sfx_data[id];
 sfx_buf[ch-1].nsamples=sfx_len[id];
 ndspChnWaveBufAdd(ch,&sfx_buf[ch-1]);}
void sfx_play(int id){sfx_play_rate(id,100);}
#else
void audio_init(void){}
void audio_exit(void){}
void music_play(int track){(void)track;}
void audio_update(void){}
void sfx_play(int id){(void)id;}
void sfx_play_rate(int id,int rate_pct){(void)id;(void)rate_pct;}
#endif
