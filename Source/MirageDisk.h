// Unofficial MIRACLE DSP extension, SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace mirage_disk {
using Bytes = std::vector<std::uint8_t>;
constexpr int tracks=80, trackBytes=5632, largeBytes=5120;
struct Sample {
    std::string name;
    Bytes pcm;
    int loopStart=-1, loopEnd=-1; // exclusive end
};
inline unsigned le16(const Bytes& b, size_t i) { return b[i] | (unsigned(b[i+1])<<8); }
inline unsigned crcByte(unsigned crc, unsigned b) {
    crc ^= b<<8;
    for(int k=0;k<8;++k) crc=((crc<<1)^((crc&0x8000)?0x1021:0))&0xffff;
    return crc;
}
// Decode only required large sectors; boot and sequence sectors are not needed.
inline bool decodeTrack(const Bytes& bytes, int cylinder, Bytes& raw) {
    if(bytes.empty()) return false;
    const size_t n=bytes.size()*8;
    auto bit=[&](size_t p){p%=n; return (bytes[p/8]>>(p%8))&1u;};
    auto word=[&](size_t p){unsigned w=0; for(int j=0;j<16;++j) w=(w<<1)|bit(p+j); return w;};
    auto data=[&](size_t p){unsigned b=0; for(int j=0;j<8;++j) b=(b<<1)|bit(p+2*j+1); return b;};
    auto valid=[&](size_t p,int count){
        unsigned crc=0xffff;
        for(int j=0;j<3;++j) crc=crcByte(crc,0xa1);
        for(int j=0;j<count+2;++j) crc=crcByte(crc,data(p+16*j));
        return crc==0;
    };
    std::array<bool,5> found{};
    int pending=-1;
    size_t pendingAt=0;
    unsigned rolling=0;
    // Scan two revolutions so ID/data split at the index is handled.
    for(size_t p=0;p<n*2+15;++p) {
        rolling=((rolling<<1)|bit(p))&0xffff;
        if(p<15 || rolling!=0x4489) continue;
        size_t sync=p-15;
        if(word(sync+16)!=0x4489 || word(sync+32)!=0x4489) continue;
        size_t mark=sync+48;
        unsigned m=data(mark);
        if(m==0xfe) {
            pending=-1;
            unsigned c=data(mark+16),h=data(mark+32),r=data(mark+48),z=data(mark+64);
            if(c==unsigned(cylinder)&&h==0&&r<5&&z==3&&valid(mark,5)) {
                pending=int(r); pendingAt=mark;
            }
        } else if(m==0xfb || m==0xf8) {
            if(pending>=0 && mark-pendingAt<4096 && valid(mark,1025)) {
                const size_t dst=size_t(cylinder)*trackBytes+size_t(pending)*1024;
                for(int j=0;j<1024;++j) raw[dst+j]=std::uint8_t(data(mark+16*(j+1)));
                found[size_t(pending)]=true;
                if(std::all_of(found.begin(),found.end(),[](bool x){return x;})) return true;
            }
            pending=-1;
        }
    }
    return false;
}
inline bool decodeHfe(const Bytes& in, Bytes& raw, std::string& error) {
    if(in.size()<512 || std::memcmp(in.data(),"HXCPICFE",8)!=0 || in[8]!=0) {
        error="Only standard HFE v1 is supported"; return false;
    }
    if(in[9]<80 || in[10]<1 || in[11]!=0) { error="Not an 80-track IBM MFM HFE"; return false; }
    size_t lut=size_t(le16(in,18))*512;
    if(lut<512 || lut+tracks*4>in.size()) {error="Invalid HFE track table";return false;}
    raw.assign(tracks*trackBytes,0);
    for(int t=2;t<tracks;++t) {
        size_t off=size_t(le16(in,lut+4*t))*512;
        size_t side=le16(in,lut+4*t+2)/2;
        if(off<lut+tracks*4 || !side || side>32768) {error="Invalid HFE track";return false;}
        Bytes stream; stream.reserve(side);
        for(size_t k=0;k<side;) {
            size_t p=off+(k/256)*512, count=std::min(size_t(256),side-k);
            if(p>in.size() || count>in.size()-p) {error="Truncated HFE track";return false;}
            stream.insert(stream.end(),in.begin()+p,in.begin()+p+count); k+=count;
        }
        if(!decodeTrack(stream,t,raw)) {error="Missing/CRC-invalid sample sector on track "+std::to_string(t);return false;}
    }
    return true;
}
inline std::vector<Sample> extract(const Bytes& raw) {
    std::vector<Sample> out;
    if(raw.size()!=tracks*trackBytes) return out;
    for(int bank=0;bank<6;++bank) {
        Bytes b; b.reserve(13*largeBytes);
        for(int t=2+13*bank;t<2+13*(bank+1);++t)
            b.insert(b.end(),raw.begin()+t*trackBytes,raw.begin()+t*trackBytes+largeBytes);
        for(int w=0;w<8;++w) {
            size_t p=w*24+16;
            int start=int(b[p])*256, end=(int(b[p+1])+1)*256;
            if(end<=start || end>65536) continue;
            Sample s;
            s.pcm.assign(b.begin()+1024+start,b.begin()+1024+end);
            if(std::all_of(s.pcm.begin(),s.pcm.end(),[&](auto x){return x==s.pcm.front();})) continue;
            int ls=int(b[p+2])*256-start, le=int(b[p+3])*256+b[p+4]+1-start;
            if(ls>=0&&le>ls&&le<=end-start) {s.loopStart=ls;s.loopEnd=le;}
            s.name=std::string(bank%2?"Upper ":"Lower ")+std::to_string(bank/2+1)+" - WS "+std::to_string(w+1);
            // Do not display identical sample and loop data multiple times within a bank.
            bool duplicate=false;
            for(const auto& old:out) if(old.name.substr(0,7)==s.name.substr(0,7)&&old.pcm==s.pcm&&old.loopStart==s.loopStart&&old.loopEnd==s.loopEnd) {duplicate=true;break;}
            if(!duplicate) out.push_back(std::move(s));
        }
    }
    return out;
}
inline std::vector<Sample> read(const Bytes& bytes,std::string& error) {
    Bytes raw;
    if(bytes.size()>=8 && (!std::memcmp(bytes.data(),"HXCPICFE",8)||!std::memcmp(bytes.data(),"HXCHFEV3",8))) {
        if(!decodeHfe(bytes,raw,error)) return {};
    } else if(bytes.size()==tracks*trackBytes) raw=bytes;
    else {error="Not a 450560-byte Mirage IMG/EDM or supported HFE";return {};}
    auto result=extract(raw);
    if(result.empty()) error="No playable wavesamples found";
    return result;
}
}
