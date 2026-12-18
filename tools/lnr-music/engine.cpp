// N64ever-LNR. Portable, local-only converter for the external music profile.
// Build this same translation unit on the host for round trip tests.
#include "engine.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <cstdint>
#include <fstream>
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#include <sys/stat.h>
#endif
#include <cstdio>
#include <memory>
#include <stdexcept>
#include <system_error>
#define DR_WAV_IMPLEMENTATION
#include "dr_wav.h"
#define DR_MP3_IMPLEMENTATION
#include "dr_mp3.h"
#include "libvadpcm.h"
#include "libsamplerate.h"

namespace lnr {
using std::vector;
using std::string;
using Error=std::runtime_error;
using Path=fs::path;
constexpr int rate=22050;
static string extension(const Path& p) {
    auto ext=p.extension().u8string();
    for(char& c:ext) if(c>='A'&&c<='Z') c+='a'-'A';
    return ext;
}

struct Source {
    drwav wav{};
    drmp3 mp3{};
    bool music;
    unsigned hz,ch;
    explicit Source(const Path &path):music(extension(path)==".mp3") {
#ifdef _WIN32
        bool ok=music?drmp3_init_file_w(&mp3,path.c_str(),nullptr):drwav_init_file_w(&wav,path.c_str(),nullptr);
#else
        bool ok=music?drmp3_init_file(&mp3,path.c_str(),nullptr):drwav_init_file(&wav,path.c_str(),nullptr);
#endif
        if(!ok) throw Error("No se pudo leer el MP3 o WAV.");
        hz=music?mp3.sampleRate:wav.sampleRate;
        ch=music?mp3.channels:wav.channels;
    }
    ~Source() { if(music) drmp3_uninit(&mp3); else drwav_uninit(&wav); }
    int read(float *b,int n) {
        return music?drmp3_read_pcm_frames_f32(&mp3,n,b):drwav_read_pcm_frames_f32(&wav,n,b);
    }
};
static vector<int16_t> pcm(const Path& path) {
    Source s(path);
    if((s.ch!=1&&s.ch!=2)||s.hz<8000||s.hz>192000)
        throw Error("Usa audio mono o estéreo de 8 a 192 kHz.");
    int err=0;
    std::unique_ptr<SRC_STATE,decltype(&src_delete)> filter(nullptr,src_delete);
    if(s.hz!=rate) {
        filter.reset(src_new(SRC_SINC_MEDIUM_QUALITY,s.ch,&err));
        if(!filter) throw Error("No se pudo preparar el remuestreo.");
    }
    const int block=8192;
    vector<float> input(block*2),work(4*block*2);
    vector<int16_t> dest;
    for(;;) {
        int n=s.read(input.data(),block);
        bool last=n<block;
        for(int i=0;i<n*int(s.ch);++i) if(!std::isfinite(input[i])) input[i]=0;
        float* take=input.data();
        if(filter) {
            SRC_DATA io{};
            io.data_in=take; io.input_frames=n;
            io.data_out=work.data(); io.output_frames=block*4;
            io.src_ratio=double(rate)/s.hz; io.end_of_input=last;
            if(src_process(filter.get(),&io) || io.input_frames_used!=n)
                throw Error("No se pudo remuestrear la pista.");
            n=io.output_frames_gen; take=work.data();
        }
        size_t pos=dest.size();
        if(pos+2*n>size_t(rate)*2*3600) throw Error("Divide las pistas de más de una hora.");
        dest.resize(pos+2*n);
        for(int i=0;i<n;i++) for(unsigned c=0;c<2;++c) {
            float a=take[s.ch*i+(s.ch==1?0:c)];
            dest[pos+i*2+c]=int16_t(std::lround(std::clamp(a*32768.f,-32768.f,32767.f)));
        }
        if(last) break;
    }
    if(dest.size()<8192) throw Error("Pista vacía o demasiado corta.");
    return dest;
}

static vector<uint8_t> encode(const Path& source) {
    auto samples=pcm(source);
    uint32_t len=samples.size()/2;
    size_t frames=((len+31u)/32)*2;
    samples.resize(frames*32,0);
    vector<int16_t> mono(frames*16);
    vector<uint8_t> data(380+frames*18), compressed(frames*9);
    auto u32=[&](size_t pos,uint32_t n){
        for(int j=3;j>=0;--j) { data[pos+j]=uint8_t(n); n>>=8; }
    };
    memcpy(data.data(),"WV64",4);
    data[4]=6; data[5]=1; data[6]=2; data[7]=16;
    u32(8,rate); u32(12,len); u32(16,0); u32(20,380); u32(24,48);
    data[28]=4; data[29]=2;
    vadpcm_params spec{};spec.predictor_count=4;spec.min_residual=-8;spec.max_residual=7;
    for(unsigned ch=0;ch<2;ch++) {
        vadpcm_vector book[8]{};
        for(size_t i=0;i<mono.size();++i) mono[i]=samples[2*i+ch];
        if(vadpcm_encode(&spec,book,frames,compressed.data(),mono.data(),nullptr))
            throw Error("Falló la codificación VADPCM.");
        size_t at=124+128*ch;
        for(const auto& row:book) for(auto v:row.v) {
            data[at++]=uint16_t(v)>>8;
            data[at++]=uint8_t(v);
        }
        for(size_t i=0;i<frames;++i) {
            if((compressed[9*i]&15)>3) throw Error("Predictor no válido.");
            memcpy(data.data()+380+18*i+9*ch,compressed.data()+9*i,9);
        }
    }
    return data;
}

static Path output(const Path& src,const Path& dir,const vector<uint8_t>& data) {
    string base=src.stem().u8string();
    for(char &c:base) if((unsigned char)c<32 || strchr("<>:\"/\\|?*#;=[]",c)) c='_';
    if(base.empty() || base[0]=='.' || base[0]==' ') base="LNR-"+base;
    if(base.size()>172) {
        size_t end=172;
        while((base[end]&0xc0)==0x80) --end;
        base.resize(end);
    }
    for(int k=1;k<10000;k++) {
        auto filename=base+(k==1?"":" ("+std::to_string(k)+")")+".wav64";
        Path dst=dir/fs::u8path(filename);
#ifdef _WIN32
        int fd=_wopen(dst.c_str(),_O_CREAT|_O_EXCL|_O_WRONLY|_O_BINARY,_S_IREAD|_S_IWRITE);
        FILE *f=fd<0?nullptr:_fdopen(fd,"wb");
        if(fd>=0&&!f) { _close(fd); _wremove(dst.c_str());throw Error("Error de escritura."); }
#else
        FILE *f=fopen(dst.c_str(),"wbx");
#endif
        if(!f) {
            if(errno==EEXIST || fs::exists(dst)) continue;
            throw Error("No se puede crear el archivo de salida.");
        }
        bool ok=fwrite(data.data(),1,data.size(),f)==data.size();
        if(fclose(f)!=0 || !ok) {
            std::error_code ignore;fs::remove(dst,ignore);
            throw Error("Error de escritura. Comprueba el espacio disponible.");
        }
        return dst;
    }
    throw Error("Demasiados archivos con el mismo nombre.");
}
Report convert(const Paths& sources,const Path& out,const Notify& update) {
    Report counts;
    Paths jobs;
    auto add=[&](const Path& p) {
        auto ext=extension(p);
        if(ext==".mp3"||ext==".wav") jobs.push_back(p);
    };
    for(auto &p:sources) {
        std::error_code ec;
        if(fs::is_regular_file(p,ec)) {add(p);continue;}
        fs::recursive_directory_iterator it(p,fs::directory_options::skip_permission_denied,ec),end;
        for(;!ec && it!=end;it.increment(ec))
            if(!it->is_symlink(ec) && it->is_regular_file(ec)) add(it->path());
        if(ec){++counts.failed;update(0,0,p,"No se pudo explorar.");}
    }
    std::sort(jobs.begin(),jobs.end());
    jobs.erase(std::unique(jobs.begin(),jobs.end()),jobs.end());
    if(jobs.empty()) {++counts.failed;update(0,0,{},"No hay MP3 ni WAV para convertir.");return counts;}
    for(size_t j=0;j<jobs.size();j++) {
        auto &src=jobs[j]; update(j,jobs.size(),src,"...");
        try {
            fs::create_directories(out);
            auto dst=output(src,out,encode(src));
            ++counts.ok;update(j+1,jobs.size(),dst,"OK");
        } catch(const std::bad_alloc&) {
            ++counts.failed;update(j+1,jobs.size(),src,"Memoria insuficiente.");
        } catch(const std::exception& e) {
            ++counts.failed;update(j+1,jobs.size(),src,e.what());
        }
    }
    return counts;
}
}
#ifndef _WIN32
#include <iostream>
int main(int argc,char **argv){
    if(argc<3) return 2;
    lnr::Paths src;
    for(int i=2;i<argc;i++) src.emplace_back(argv[i]);
    return lnr::convert(src,argv[1],[](auto,auto,const auto& path,auto msg){
        std::cout<<msg<<" "<<path<<"\n";
    }).failed!=0;
}
#endif
