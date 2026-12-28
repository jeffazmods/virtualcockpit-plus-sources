#pragma once
#include "dessin.h"
// Les icônes que le jeu tient pour sa propre carte. On les lit, on n'y écrit jamais. Adresses de la version 1.0.2.1.
struct Icones {
    static constexpr uint64_t Reserve=0x07BC6828,Radar=0x0999ABD0;
    struct Case { uint64_t a;uint32_t id; };
    int radar=0;
    // Les icônes vivantes que la carte du jeu montre. Si la liste « montrées » est vide, toutes.
    template<class F> std::vector<Case> cases(const F& lire,uint64_t base) {
        std::vector<Case> o,m;radar=0;uint64_t p=0,drap=0,g=0;struct { uint64_t a;uint32_t pas,nb; } t{};uint32_t masque=0;
        if (!lire(base+Reserve,&p,8) || !lire(p,&t,16) || !lire(p+0x28,&drap,8) || !lire(p+0x30,&masque,4) || t.pas<0x150 || t.pas>0x1000 || !t.nb || t.nb>16384) return o;
        std::vector<uint32_t> f(t.nb);std::vector<uint8_t> r((t.nb+7)/8);if (!masque || !lire(drap,f.data(),size_t(t.nb)*4)) return o;if (!lire(base+Radar,&g,8) || !lire(g+0xB38,r.data(),r.size())) std::fill(r.begin(),r.end(),uint8_t(0));
        for (uint32_t i=0;i<t.nb;i++) if (!(~f[i]&masque)) { Case c{t.a+uint64_t(i)*t.pas,i<<8|(f[i]>>24&0x7F)};o.push_back(c);if (r[i/8]>>(i%8)&1) m.push_back(c); }
        radar=int(m.size());return m.empty() ? o : m;
    }
    template<class F> bool une(const F& lire,const Case& c,Balise& b) const {
        uint8_t o[0x150];if (!lire(c.a,o,sizeof o) || o[0x14A]) return false;auto q=[&](int d) { uint64_t v;memcpy(&v,o+d,8);return v; };if (uint32_t(q(0x140))!=c.id) return false;
        b.icone=uint32_t(q(0x100));if (!b.icone) lire(q(0x128)+8,&b.icone,4);
        // Les couleurs que le jeu a calculées pour sa propre carte, rouge dans l'octet du bas : 0xF0 le dessin, 0xF4 la pastille. Pareilles : le jeu n'a pas mis de pastille, elle cacherait le dessin.
        auto rvb=[&](int d) { auto c=uint32_t(q(d));return (c&255)<<16|(c&0xFF00)|(c>>16&255); };b.teinte=rvb(0xF0);b.fond=rvb(0xF4);if (b.fond==b.teinte) b.fond=0;
        return b.icone!=0;
    }
};
