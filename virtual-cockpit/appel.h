#pragma once
#include <cstdint>
#include <cstring>
#include <vector>
// Les écrans du téléphone du jeu : appel, contacts, notifications. On les lit, on n'y écrit jamais. Adresses de la version 1.0.2.1.
struct Telephonie {
    static constexpr uint64_t Table=0x09E24948,Memoire=0x0ABC3C30,PasseVerte=0x904F71E17BE02FFC;static constexpr uint32_t EcranAppel=0xDD4396C6,ClasseAppel=0x15D17818,EcranContacts=0xC863AC9E,ClasseContacts=0x3EE8D224,EcranNotifs=0x82EA56E5,Personne=0x8C36CF96,TousLesContacts=0x7454CBFF;
    // rang : la ligne dans la liste du téléphone, titres compris. C'est ce numéro que le jeu attend pour choisir quelqu'un.
    struct Contact { uint32_t nom=0;uint64_t photo=0;int rang=0;bool operator==(const Contact& o) const { return nom==o.nom && photo==o.photo && rang==o.rang; } };
    // etat : 0 rien, 1 on appelle le joueur, 2 ça sonne chez l'autre, 3 en communication. noms : les textes possibles, le script garde le premier qui veut dire quelque chose.
    struct Appel { int etat=0;std::vector<uint32_t> noms;uint32_t statut=0;uint64_t photo=0,qui=0,chrono=0;bool contacts=false,fiche=false;   // qui, chrono : où sont ces deux textes, hors comparaison
        bool operator==(const Appel& o) const { return etat==o.etat && noms==o.noms && statut==o.statut && photo==o.photo && contacts==o.contacts && fiche==o.fiche; } };
    // Suit l'appel d'une lecture à l'autre. Rien dans l'écran d'appel ne dit que l'autre a décroché, sauf son chrono : un texte neuf chaque seconde, pour la même personne.
    struct Fil {
        int manque=0;bool decroche=false;Appel dernier;
        bool suivre(Appel& a) {   // faux : lecture à oublier
            if (dernier.etat>=2 && (!a.etat || (a.etat==2 && !a.qui)) && ++manque<=2) return false;   // au décroché, le jeu refait son écran : il manque un instant
            manque=0;decroche=a.etat==2 && (decroche || dernier.etat==1 || (dernier.etat>=2 && a.qui==dernier.qui && a.chrono!=dernier.chrono));if (decroche) a.etat=3;dernier=a;return true;
        }
    };
    static uint32_t plie(uint64_t k) { return uint32_t(k)^uint32_t(k>>32); }
    // L'objet que le script du jeu a inscrit sous ce nom. tas : la mémoire des scripts, à l'adresse rangée en base+Memoire. Le jeu ne la prête à ses fils que le temps d'un appel, ne pas la chercher là.
    template<class F> static uint64_t objet(const F& lire,uint64_t base,uint64_t tas,uint32_t nom,uint32_t classe=0) {
        struct { uint32_t n,k;uint64_t p; } t{};if (!tas || !lire(base+Table,&t,16) || !t.n || t.n>65536 || t.n&(t.n-1)) return 0;
        uint32_t h=(nom^nom>>16)*0x85EBCA6B;h=(h^h>>13)*0xC2B2AE35;h^=h>>16;uint64_t lien=0;uint8_t b[400];
        for (uint32_t i=0,g=h>>7;i<t.n && !lien;i++,g++) { if (!lire(t.p+uint64_t(g&(t.n-1))*400,b,400)) return 0;bool vide=false;for (int k=0;k<16;k++) { uint32_t c;memcpy(&c,b+16+k*24,4);if (b[k]==(h&127) && c==nom) memcpy(&lien,b+24+k*24,8);vide|=b[k]==0x80; }if (vide) break; }
        uint32_t m=0,pas=0,cl=0;uint64_t d=0,o=0,v=0;if (!lien || !lire(lien+0x4C0,&m,4) || !(m>>31)) return 0;const uint64_t bac=tas+uint64_t(m&15)*64;
        if (!lire(bac+0x159C,&pas,4) || !lire(bac+0x1590,&d,8) || !lire(d+uint64_t(m>>4&0xFFFF)*pas,&o,8)) return 0;o&=(1ull<<56)-1;
        return !classe || (lire(o,&v,8) && lire(v+0x18,&cl,4) && cl==classe) ? o : 0;
    }
    // Chaque ligne est rangée dans une petite boîte : l'objet lui-même est à +8. Une boîte illisible garde sa place, à zéro.
    template<class F> static std::vector<uint64_t> elements(const F& lire,uint64_t liste) {
        std::vector<uint64_t> r;uint64_t s=0;uint32_t n=0,place=0;liste&=(1ull<<56)-1;if (liste<0x10000 || !lire(liste+8,&s,8) || !lire(liste+0x10,&n,4) || !n || n>300) return r;s&=(1ull<<56)-1;if (!lire(s+8,&place,4) || place<n || place>4096) return r;r.resize(n);if (!lire(s+0x28,r.data(),size_t(n)*8)) r.clear();for (auto& x:r) { uint64_t o=0;x=lire((x&(1ull<<56)-1)+8,&o,8) ? o&(1ull<<56)-1 : 0; }return r;
    }
    template<class F> static std::vector<Contact> contacts(const F& lire,uint64_t base,uint64_t tas,int liste) {   // liste : 0x30 les contacts proposés, 0x38 tous les contacts
        std::vector<Contact> r;uint64_t o=objet(lire,base,tas,EcranContacts,ClasseContacts),l=0;if (!o || !lire(o+8+liste,&l,8)) return r;int rang=-1;
        for (auto x:elements(lire,l)) { uint8_t b[0x18];rang++;if (!lire(x+8,b,sizeof b)) continue;uint32_t qui,genre;memcpy(&qui,b,4);memcpy(&genre,b+4,4);Contact c;c.rang=rang;memcpy(&c.nom,b+8,4);memcpy(&c.photo,b+0x10,8);if (c.nom && genre==Personne && qui!=TousLesContacts) r.push_back(c); }return r;
    }
    // estPhoto dit si un nombre est le code d'un portrait connu.
    template<class F,class P> static Appel appel(const F& lire,uint64_t base,uint64_t tas,const P& estPhoto) {
        Appel a;uint8_t b[0xC0];auto q=[&](int d) { uint64_t v;memcpy(&v,b+d,8);return v; };auto texte=[](uint64_t v) { return v>>32 ? 0u : uint32_t(v); };   // au-delà de 32 bits, ce n'est plus un code de texte
        if (auto o=objet(lire,base,tas,EcranContacts,ClasseContacts)) if (lire(o+8,b,0x80)) a.contacts=true,a.fiche=b[0x7E]!=0;
        if (auto o=objet(lire,base,tas,EcranAppel,ClasseAppel)) if (lire(o+8,b,0x58)) { a.etat=2;a.qui=q(0x30);a.chrono=q(0x38);if (auto n=texte(q(0x30))) a.noms.push_back(n);a.statut=texte(q(0x38));a.photo=q(0x40);return a; }
        // Personne n'a encore décroché : l'appel n'est qu'une notification, reconnue à la pastille verte du téléphone.
        uint64_t champs[16];if (auto o=objet(lire,base,tas,EcranNotifs)) if (lire(o+8,champs,sizeof champs)) for (auto l:champs) for (auto x:elements(lire,l)) {
            if (!lire(x+8,b,sizeof b)) continue;bool verte=false;for (int d=0;d<0xC0;d+=8) verte|=q(d)==PasseVerte;if (!verte) continue;
            a.etat=1;for (int d=0;d<0xC0;d+=8) { auto v=q(d);if (v!=PasseVerte && estPhoto(v)) a.photo=v;else if (v>0xFFFF && !(v>>32) && a.noms.size()<6) a.noms.push_back(uint32_t(v)); }return a;
        }
        return a;
    }
};
