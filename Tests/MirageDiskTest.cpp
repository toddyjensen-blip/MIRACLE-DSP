// SPDX-License-Identifier: AGPL-3.0-or-later
#include "../Source/MirageDisk.h"
#include <iostream>
using namespace mirage_disk;
int main() {
    Bytes raw(tracks*trackBytes,128);
    // Construct one two-page wavesample, all other descriptors invalid.
    for(int bank=0;bank<6;++bank) for(int w=0;w<8;++w) {
        size_t p=(2+bank*13)*trackBytes+w*24+16;
        raw[p]=255; raw[p+1]=0;
    }
    size_t p=2*trackBytes+16;
    raw[p]=0;raw[p+1]=1;raw[p+2]=1;raw[p+3]=1;raw[p+4]=127;
    raw[2*trackBytes+1024]=0;raw[2*trackBytes+1025]=255;
    std::string e;
    auto s=read(raw,e);
    if(s.size()!=1||s[0].pcm.size()!=512||s[0].pcm[0]!=0||s[0].pcm[1]!=255||s[0].loopStart!=256||s[0].loopEnd!=384) return 1;
    if(!read(Bytes(16),e).empty()) return 2;
    // Generate independent MFM test track with CRC; interleaved sector IDs.
    Bytes stream;unsigned bits=0,prev=0;
    auto bit=[&](unsigned v){if(bits%8==0)stream.push_back(0);stream.back()|=std::uint8_t(v<<(bits%8));++bits;};
    auto word=[&](unsigned v){for(int i=15;i>=0;--i)bit((v>>i)&1);prev=v&1;};
    auto data=[&](unsigned v){for(int i=7;i>=0;--i){unsigned d=(v>>i)&1;bit(!prev&&!d);bit(d);prev=d;}};
    auto field=[&](const Bytes& v){unsigned crc=0xffff;for(int i=0;i<3;++i){word(0x4489);crc=crcByte(crc,0xa1);}for(auto d:v){data(d);crc=crcByte(crc,d);}data(crc>>8);data(crc&255);};
    for(int sector:{3,0,4,1,2}) {
        for(int i=0;i<20;++i)data(0x4e);
        field(Bytes{0xfe,2,0,std::uint8_t(sector),3});
        for(int i=0;i<22;++i)data(0x4e);
        Bytes payload(1025,std::uint8_t(sector+10));payload[0]=0xfb;field(payload);
    }
    Bytes decoded(tracks*trackBytes,0);
    if(!decodeTrack(stream,2,decoded))return 3;
    for(int s=0;s<5;++s)for(int j=0;j<1024;++j)if(decoded[2*trackBytes+s*1024+j]!=s+10)return 4;
    if(decodeTrack(stream,3,decoded))return 5;
    std::cout<<"Mirage IMG extraction and MFM sector tests passed\n";
}
