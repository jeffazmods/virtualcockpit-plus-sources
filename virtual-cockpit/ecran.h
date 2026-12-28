#pragma once
#include <cstdint>
#include <cstring>
// Les écrans collés sur les objets du jeu. On les lit, on n'y écrit jamais. Adresses de la version 1.0.2.1.
// Dit si la voiture où l'écran « id » est branché le montre vraiment : le jeu accepte le branchement même quand il garde sa propre image.
struct Ecrans {
    static constexpr uint64_t Voitures=0x07661198,Crees=0x07661208,Branches=0x07661238;
    // Table du jeu : des groupes de 16 octets d'état puis 16 cases. voir(case) rend vrai pour s'arrêter.
    template<size_t Case,class F,class V> static bool cases(const F& lire,uint64_t table,const V& voir) {
        struct { uint32_t n,k;uint64_t p; } t{};if (!lire(table,&t,16) || !t.p || t.n>1024) return false;static thread_local uint8_t b[16+16*Case];
        for (uint32_t g=0;g<t.n;g++) if (lire(t.p+g*sizeof b,b,sizeof b)) for (int i=0;i<16;i++) if (b[i]<0x80 && voir(b+16+i*Case)) return true;
        return false;
    }
    template<class T> static T en(const uint8_t* c,size_t d) { T v;memcpy(&v,c+d,sizeof v);return v; }
    // Un champ d'un écran créé : 0x40 l'image montrée, 0x50 la cible où l'on y dessine.
    template<class F> static uint64_t cree(const F& lire,uint64_t base,int id,size_t champ) { uint64_t v=0;if (id>0) cases<0x88>(lire,base+Crees,[&](const uint8_t* c) { if (en<int>(c,0)!=id) return false;v=en<uint64_t>(c,8+champ);return true; });return v; }
    // 0 : branché nulle part. 1 : branché, mais la voiture montre autre chose. 2 : c'est bien lui qu'on voit.
    template<class F> static int etat(const F& lire,uint64_t base,int id) {
        uint64_t cle=0;if (id<=0) return 0;
        if (!cases<0x10>(lire,base+Branches,[&](const uint8_t* c) { if (en<int>(c,8)!=id || !(c[13]&4)) return false;cle=en<uint64_t>(c,0);return true; })) return 0;
        const uint64_t image=cree(lire,base,id,0x40);
        bool bon=false;cases<0x210>(lire,base+Voitures,[&](const uint8_t* c) { if (en<uint64_t>(c,0)!=cle) return false;c+=8;bon=image && en<uint64_t>(c,0x40)==image && en<int16_t>(c,0x72)==-1 && !(c[0x6D]&0x0C);return true; });
        return bon ? 2 : 1;
    }
};
