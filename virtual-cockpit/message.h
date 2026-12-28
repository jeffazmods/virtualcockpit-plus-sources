#pragma once
#include <cmath>
#include <cstdlib>
#include <string>
#include <windows.h>
// Lecture des messages du script. Une clé ne peut pas être imitée par un texte : ses guillemets y sont précédés d'un \.
inline double nombre(const std::string& s,const char* cle) { auto k="\""+std::string(cle)+"\":";auto a=s.find(k);double v=a==s.npos ? 0 : strtod(s.c_str()+a+k.size(),nullptr);return std::isfinite(v) ? v : 0; }
inline std::wstring large(const std::string& s) { int n=MultiByteToWideChar(CP_UTF8,0,s.data(),int(s.size()),nullptr,0);std::wstring w(n,0);MultiByteToWideChar(CP_UTF8,0,s.data(),int(s.size()),w.data(),n);return w; }
inline std::wstring texte(const std::string& s,const char* cle) {
    auto k="\""+std::string(cle)+"\":\"";auto a=s.find(k);std::wstring r;std::string brut;if (a==s.npos) return r;auto vider=[&] { r+=large(brut);brut.clear(); };
    for (size_t i=a+k.size();i<s.size() && s[i]!='"';i++) {
        if (s[i]!='\\') { brut+=s[i];continue; }
        if (++i>=s.size()) break;
        if (s[i]=='u' && i+4<s.size()) { vider();r+=wchar_t(strtoul(s.substr(i+1,4).c_str(),nullptr,16));i+=4; }
        else brut+=s[i]=='n' ? '\n' : s[i]=='t' ? '\t' : s[i];
    }
    vider();return r;
}
inline std::vector<std::wstring> couper(const std::wstring& s,wchar_t c) { std::vector<std::wstring> r;size_t a=0;if (s.empty()) return r;for (;;) { auto b=s.find(c,a);r.push_back(s.substr(a,b==s.npos ? b : b-a));if (b==s.npos) return r;a=b+1; } }
