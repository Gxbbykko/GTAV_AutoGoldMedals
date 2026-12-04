#include "GameProfile.h"
#include "GTAVLegacy/LegacyProfile.h"
#include "GTAVLegacy/LegacyBytecode.h"
#include <Windows.h>
#include <bcrypt.h>
#include <array>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>
namespace agm {
namespace {
struct HashHandles {
    BCRYPT_ALG_HANDLE alg{}; BCRYPT_HASH_HANDLE hash{};
    ~HashHandles() { if(hash) BCryptDestroyHash(hash); if(alg) BCryptCloseAlgorithmProvider(alg,0); }
};
}
const GameProfile* VerifyExecutable() noexcept {
    try {
        std::wstring name(32768, L'\0');
        const auto n=GetModuleFileNameW(nullptr,name.data(),static_cast<DWORD>(name.size()));
        if(!n || n>=name.size()) return nullptr;
        name.resize(n);
        const std::filesystem::path path(name);
        const GameProfile* selected=nullptr;
        constexpr std::array<UCHAR,32> enhancedDigest{0xB4,0x8E,0x80,0xF5,0xFC,0x89,0x9E,0xB8,0x9E,0x5D,0xCC,0x9F,0x3B,0x68,0xE9,0x55,0x1C,0xC8,0xDC,0xFA,0xC7,0x8B,0x2A,0x94,0x0B,0x20,0x7E,0x56,0x9E,0x99,0x87,0xEA};
        const std::array<UCHAR,32>* expected=nullptr;
        const auto sizeOnDisk=std::filesystem::file_size(path);
        if (_wcsicmp(path.filename().c_str(), L"GTA5_Enhanced.exe")==0 && sizeOnDisk==55819384) {
            selected=&Enhanced1158; expected=&enhancedDigest;
        } else if (_wcsicmp(path.filename().c_str(), legacy::ExecutableName.data())==0 && sizeOnDisk==legacy::ExecutableSize) {
            selected=&legacy::Profile(); expected=&legacy::ExecutableSha256();
        } else return nullptr;
        std::ifstream in(path,std::ios::binary);
        if(!in) return nullptr;
        HashHandles h;
        if(BCryptOpenAlgorithmProvider(&h.alg,BCRYPT_SHA256_ALGORITHM,nullptr,0)<0) return nullptr;
        DWORD size{}, out{};
        if(BCryptGetProperty(h.alg,BCRYPT_OBJECT_LENGTH,reinterpret_cast<PUCHAR>(&size),sizeof(size),&out,0)<0 || !size) return nullptr;
        std::vector<UCHAR> object(size);
        // Hash handle must be destroyed before its backing buffer.
        struct Guard { BCRYPT_HASH_HANDLE& v; ~Guard(){ if(v){ BCryptDestroyHash(v); v=nullptr; } } } guard{h.hash};
        if(BCryptCreateHash(h.alg,&h.hash,object.data(),size,nullptr,0,0)<0) return nullptr;
        std::array<UCHAR,65536> buf{};
        while(in) {
            in.read(reinterpret_cast<char*>(buf.data()),static_cast<std::streamsize>(buf.size()));
            const auto got=in.gcount();
            if(got>0 && BCryptHashData(h.hash,buf.data(),static_cast<ULONG>(got),0)<0) return nullptr;
        }
        if(!in.eof() || in.bad()) return nullptr;
        std::array<UCHAR,32> digest{};
        if(BCryptFinishHash(h.hash,digest.data(),static_cast<ULONG>(digest.size()),0)<0) return nullptr;
        return digest==*expected ? selected : nullptr;
    } catch(...) { return nullptr; }
}
std::string_view ProfileName(const GameProfile& p) noexcept {
    return p.edition==Edition::Legacy ? legacy::ProfileName : "ENHANCED_1.0.1158.16";
}
bool VerifyLegacyCode(std::span<const std::uint8_t> code, bool normalized) noexcept {
    try {
        if(code.size()!=legacy::Profile().codeSize) return false;
        HashHandles h;
        if(BCryptOpenAlgorithmProvider(&h.alg,BCRYPT_SHA256_ALGORITHM,nullptr,0)<0) return false;
        DWORD size{}, out{};
        if(BCryptGetProperty(h.alg,BCRYPT_OBJECT_LENGTH,reinterpret_cast<PUCHAR>(&size),sizeof(size),&out,0)<0 || !size) return false;
        std::vector<UCHAR> object(size);
        struct Guard { BCRYPT_HASH_HANDLE& v; ~Guard(){ if(v){ BCryptDestroyHash(v); v=nullptr; } } } guard{h.hash};
        if(BCryptCreateHash(h.alg,&h.hash,object.data(),size,nullptr,0,0)<0) return false;
        if(BCryptHashData(h.hash,const_cast<PUCHAR>(code.data()),static_cast<ULONG>(code.size()),0)<0) return false;
        std::array<UCHAR,32> digest{};
        if(BCryptFinishHash(h.hash,digest.data(),static_cast<ULONG>(digest.size()),0)<0) return false;
        constexpr char hex[]="0123456789abcdef";
        std::array<char,64> text{};
        for(std::size_t i=0;i<digest.size();++i) { text[2*i]=hex[digest[i]>>4]; text[2*i+1]=hex[digest[i]&15]; }
        return std::string_view(text.data(),text.size()) == (normalized?legacy::RoundedCodeSha256:legacy::OriginalCodeSha256);
    } catch(...) { return false; }
}
}