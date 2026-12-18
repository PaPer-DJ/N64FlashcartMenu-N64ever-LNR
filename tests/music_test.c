#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
/* Inject memory pressure into the service probes, not the decoder. */
static size_t available = SIZE_MAX;
static void *checked_malloc(size_t n) { return n<=available ? malloc(n) : NULL; }

#define malloc checked_malloc
#include "../src/menu/mp3_player.c"
#include "../src/menu/bgm.c"
#undef malloc
#include "music_host/reader.inc"

static unsigned audible;
static uint64_t pcm_hash;
static bool sound_initialized=true;
static unsigned fake_time,to_write;
static short audio_out[2];
static void poll_pcm(void);
static bool audio_can_write(void){return to_write!=0;}
static void audio_write_end(void){assert(to_write);to_write--;}
static short *audio_write_begin(void){return audio_out;}
static int audio_get_buffer_length(void){return 1;}
static void mixer_poll(short *out,int n){assert(n==1 && out==audio_out);poll_pcm();}
static void mixer_try_play(void){assert(0);}
static unsigned get_ticks_ms(void){return fake_time;}
#include "pump.inc"
void cover_step(int n);

static void poll_pcm(void) {
    assert(stream && stream->read && running && !internal);
    int n = (int)(stream->frequency/25.0f+7)&~7;
    samplebuffer_t buf;
    memset(&buf,0x55,sizeof buf);
    stream->read(stream->ctx,&buf,0,n,false);
    assert(buf.size==n);
    for(int j=0;j<n*stream->channels;j++) pcm_hash=pcm_hash*65599u+(unsigned short)buf.pcm[j];
    for(int j=0;j<n*stream->channels;j++) audible+=buf.pcm[j]!=0;
    for(int j=n*stream->channels;j<4608;j++) assert(buf.pcm[j]==0x5555);
}
static void turn(const char *root,settings_t *s) {
    unsigned before=starts; audible=0;
    for(int i=0;i<110 && starts==before;i++) {
        unsigned visits=scans;
        if (i%2) {
            bgm_tick(root,s,true);
            bgm_tick(root,s,true);
        }
        if (starts!=before) break;
        poll_pcm();
        bgm_tick(root,s,false);
        if (starts==before) assert(scans==visits);
    }
    assert(audible>2000 && starts==before+1);
}
/* Confirm the same samples in the same order with one or several free
   AI slots, early decoding, real DFS sprites and no idle iterations. */
static void interleaved(const char *root,settings_t *s) {
    const char *names[]={"A.MP3","b.mp3","c.mp3","profile96.mp3"};
    settings_t c=*s;c.bgm_source=BGM_SINGLE;
    int jobs=0;
    for(int t=0;t<4;t++) {
        strcpy(c.bgm_track,names[t]);
        uint64_t ref=0;
        for(int pass=0;pass<2;pass++) {
            bgm_apply(root,&c);assert(!internal && p);
            if (t==3) assert(p->info.hz==22050 && p->wave.channels==2);
            pcm_hash=0;
            for(int i=0;i<5;i++){
                if(!pass) { poll_pcm();poll_pcm();poll_pcm(); }
                else {
                    to_write=3; fake_time+=120;
                    assert(!sound_before_art() && to_write==1);
                    sound_checkpoint();assert(!to_write && sound_before_art());
                    for(int j=0;j<5;j++) { cover_step(jobs++); sound_checkpoint(); assert(sound_before_art()); }
                }
                assert(!mp3player_is_finished() && p->queued<=2);
            }
            if(!pass) ref=pcm_hash;
            else assert(ref && pcm_hash==ref);
        }
    }
    printf("PCM identical with %d interleaved sprite decodes. MP3 48, 44.1, 22.05 kHz. Simulated AI clock.\n",jobs);
}
int main(int argc, char **argv) {
    assert(argc==2); char *root=argv[1];
    settings_t s={.bgm_volume=3};
    bgm_resume(root,&s);
    for(int i=0;i<10000;i++) bgm_tick(root,&s,true);
    assert(!running && !p && !scans && !bgm_playing());
    s.bgm_enabled=true;
    bgm_apply(root,&s); assert(internal && !p && bgm_heap_bytes()==6144 && gain>0.29f && gain<0.31f);
    s.bgm_volume=8; bgm_set_level(&s);
    assert(gain>0.79f && !scans && wav_plays==1);
    for(int i=0;i<1000;i++) bgm_resume(root,&s);
    assert(wav_plays==1 && !scans);
    for(int i=0;i<100;i++) {
        bgm_cycle(root,&s,-1); assert(s.bgm_source==BGM_NEON);
        bgm_apply(NULL,&s);
        assert(!strcmp(rom_track,"rom:/01-Anden-de-neon.wav64") && builtin.loop);
        assert(active==NEON && !strcmp(bgm_playing(),"Andén de neón"));
        for(int k=0;k<256;k++) bgm_tick(NULL,&s,k%2);
        bgm_cycle(root,&s,1); assert(s.bgm_source==BGM_ORBIT);
        bgm_apply(NULL,&s);
        assert(!strcmp(rom_track,"rom:/bgm.wav64") && builtin.loop);
        assert(active==ORBIT && !strcmp(bgm_playing(),"Órbita 64"));
    }
    assert(!scans && !current && !p && wav_plays==201);
    interleaved(root,&s);
    char profile[512];
    snprintf(profile,sizeof(profile),"%s" BGM_FOLDER "/profile96.mp3",root);
    assert(!unlink(profile));
    bgm_cycle(root,&s,1); assert(s.bgm_source==BGM_ORDER);
    bgm_apply(root,&s);
    assert(!strcmp(bgm_playing(),"A.MP3") && !internal && p && p->wave.channels==2 && p->info.hz==48000);
    turn(root,&s); assert(!strcmp(bgm_playing(),"b.mp3") && p->wave.channels==1 && p->info.hz==22050);
    turn(root,&s); assert(!strcmp(bgm_playing(),"c.mp3") && p->data_start>65536 && p->info.hz==44100);
    turn(root,&s); assert(!strcmp(bgm_playing(),"A.MP3"));
    bgm_cycle(root,&s,1); assert(s.bgm_source==BGM_SHUFFLE);
    bgm_apply(root,&s); turn(root,&s);
    bgm_cycle(root,&s,1); assert(s.bgm_source==BGM_SINGLE && !strcmp(s.bgm_track,"00.mp3"));
    bgm_apply(root,&s); assert(internal && bgm_status()==MUSIC_FILE && !p);
    unsigned visits=scans;
    for(int i=0;i<10000;i++) bgm_tick(root,&s,true);
    assert(visits==scans);
    bgm_cycle(root,&s,1); assert(!strcmp(s.bgm_track,"A.MP3"));
    bgm_apply(root,&s); visits=scans;
    for(int i=0;i<5;i++) turn(root,&s);
    assert(visits==scans && !strcmp(bgm_playing(),"A.MP3"));
    bgm_cycle(root,&s,-1); bgm_cycle(root,&s,-1); assert(s.bgm_source==BGM_SHUFFLE);
    bgm_cycle(root,&s,-1); bgm_cycle(root,&s,-1); assert(s.bgm_source==BGM_ORBIT);
    bgm_cycle(root,&s,-1); assert(s.bgm_source==BGM_NEON);
    bgm_cycle(root,&s,-1); assert(s.bgm_source==BGM_SINGLE && !strcmp(s.bgm_track,"c.mp3"));
    strcpy(s.bgm_track,"absent.mp3"); bgm_apply(root,&s); assert(internal && !p && bgm_status()==MUSIC_FILE);
    strcpy(s.bgm_track,"../A.MP3"); bgm_apply(root,&s); assert(internal && !p && bgm_status()==MUSIC_FILE);
    s.bgm_source=BGM_ORDER; bgm_apply("/dev/null",&s);
    assert(internal && !p && bgm_status()==MUSIC_FILE);
    available=64000; bgm_apply(root,&s); assert(internal && bgm_status()==MUSIC_MEMORY && !p);
    available=0; bgm_apply(root,&s); assert(!running && bgm_status()==MUSIC_MEMORY && !p);
    available=SIZE_MAX;
    for(int i=0;i<100;i++) {
        bgm_apply(root,&s); poll_pcm();
        bgm_suspend(); assert(!running && !p && !bgm_playing());
        assert(mp3player_init()==MP3PLAYER_OK);
        char file[400]; snprintf(file,sizeof file,"%s" BGM_FOLDER "/A.MP3",root);
        assert(mp3player_load(file)==MP3PLAYER_OK);
        mp3player_mute(false); assert(mp3player_play()==MP3PLAYER_OK); poll_pcm();
        assert(mp3player_toggle()==MP3PLAYER_OK && !running);
        assert(mp3player_seek(-1)==MP3PLAYER_OK && mp3player_toggle()==MP3PLAYER_OK);
        poll_pcm(); mp3player_deinit(); mp3player_deinit(); assert(!running && !p);
        bgm_resume(root,&s); poll_pcm();
        s.bgm_enabled=false; bgm_apply(root,&s); assert(!running && !p && !bgm_heap_bytes());
        s.bgm_enabled=true;
    }
    bgm_suspend(); assert(!folder && !builtin.open && !current && !stream && !p);
    char file[512],target[512];
    snprintf(file,sizeof file,"%s/track.wav64",root);
    check_stream(file);
    mp3player_mixer_init();  /* Direct stream fixture leaves WAV64 limits. */
    snprintf(target,sizeof target,"%s" BGM_FOLDER "/D.wav64",root);
    assert(!rename(file,target));
    char demo[512],bad[512];
    snprintf(demo,sizeof demo,"%s" BGM_FOLDER "/01-Anden-de-neon.wav64",root);
    snprintf(bad,sizeof bad,"%s" BGM_FOLDER "/00.mp3",root);
    assert(!unlink(bad) && !rename(target,demo));
    s.bgm_enabled=true; s.bgm_source=BGM_ORDER; bgm_resume(root,&s);
    assert(active==EXTERNAL && !strcmp(bgm_playing(),"A.MP3"));
    for(int i=0;i<3;i++) turn(root,&s);
    assert(active==EXTERNAL_WAV && !strcmp(bgm_playing(),"01-Anden-de-neon.wav64"));
    bgm_suspend(); assert(!rename(demo,target));
    s.bgm_enabled=true;s.bgm_source=BGM_SINGLE;strcpy(s.bgm_track,"D.wav64");
    bgm_resume(root,&s);assert(active==EXTERNAL_WAV && !p && wave && wave->loop);
    for(int i=0;i<50;i++) {
        strcpy(s.bgm_track,"A.MP3");bgm_apply(root,&s);
        assert(active==EXTERNAL && p && !reader && !cookie);
        strcpy(s.bgm_track,"D.wav64");bgm_apply(root,&s);
        assert(active==EXTERNAL_WAV && wave->loop && !p);
    }
    s.bgm_source=BGM_ORDER;bgm_apply(root,&s);
    for(int i=0;i<3;i++) turn(root,&s);
    assert(active==EXTERNAL_WAV && !p && !wave->loop);
    running=false; bgm_tick(root,&s,true);
    assert(active==EXTERNAL && !reader && !strcmp(bgm_playing(),"A.MP3"));
    s.bgm_source=BGM_SINGLE;strcpy(s.bgm_track,"D.wav64");bgm_apply(root,&s);
    assert(active==EXTERNAL_WAV);
    reader->bad=true;bgm_tick(root,&s,false);
    assert(active==ORBIT && !reader && bgm_status()==MUSIC_FILE);
    bgm_suspend(); assert(!cookie && !reader && !wave && !p);
    snprintf(file,sizeof file,"%s" BGM_LEGACY_FOLDER "/archived.wav64",root);
    assert(!rename(target,file));
    strcpy(s.bgm_track,"archived.wav64");
    bgm_resume(root,&s);assert(active==EXTERNAL_WAV);bgm_suspend();
    assert(!truncate(file,400));
    bgm_resume(root,&s);assert(active==ORBIT && !reader && bgm_status()==MUSIC_FILE);bgm_suspend();
    assert(!cookie&&!reader&&!current&&!stream&&!p);
    printf("Audio OK, %u starts, %u PCM callbacks, 100 manual takeovers. Mono/stereo, large ID3, CBR/VBR, loop, ordered and shuffle, corruption, missing SD files, memory pressure and shutdown.\n",starts,reads);
}
