#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>
// Les routes du jeu autour du joueur, dans la version 1.0.2.1. `lire(adresse,où,combien)` rend faux si l'adresse est mauvaise.
struct Lieu { float x=0,y=0; };
struct Troncon { Lieu a,b;float large=0; };
constexpr uint64_t TableRoutes=0x0A9E88C0;
template<class L> std::vector<Troncon> routes(L lire,uint64_t base,Lieu p,float rayon) {
    std::vector<Troncon> r;struct Zone { bool lue=false;std::vector<uint8_t> n; };std::vector<Zone> vues(3600);
    uint64_t t=0;if (!lire(base+TableRoutes,&t,8) || !t) return r;
    auto entete=[&](int i,uint64_t& pn,uint16_t& nn,uint64_t& pl,uint16_t& nl) {
        uint64_t z=0;uint8_t e[0x20];if (i<0 || i>=3600 || !lire(t+0xC30+8*i,&z,8) || !z || !lire(z,e,sizeof e)) return false;
        memcpy(&pn,e,8);memcpy(&nn,e+8,2);memcpy(&pl,e+0x10,8);memcpy(&nl,e+0x18,2);return nn>0 && nn<5000 && nl<20000;
    };
    auto point=[&](uint16_t zone,uint16_t k,Lieu& o) {
        if (zone>=3600) return false;auto& z=vues[zone];
        if (!z.lue) { z.lue=true;uint64_t pn,pl;uint16_t nn,nl;if (entete(zone,pn,nn,pl,nl)) { z.n.resize(nn*0x34);if (!lire(pn,z.n.data(),z.n.size())) z.n.clear(); } }
        if (size_t(k+1)*0x34>z.n.size()) return false;
        memcpy(&o,&z.n[k*0x34],8);return std::isfinite(o.x) && std::isfinite(o.y);
    };
    int c0=int(std::floor((p.x-rayon)/512))+30,c1=int(std::floor((p.x+rayon)/512))+30,l0=int(std::floor((p.y-rayon)/512))+40,l1=int(std::floor((p.y+rayon)/512))+40;
    for (int l=l0;l<=l1;l++) for (int c=c0;c<=c1;c++) {
        if (c<0 || c>=60 || l<0 || l>=60) continue;
        uint64_t pn,pl;uint16_t nn,nl;if (!entete(l*60+c,pn,nn,pl,nl) || !nl) continue;
        std::vector<uint8_t> b(nl*0x20);if (!lire(pl,b.data(),b.size())) continue;
        for (int i=0;i<nl;i++) {
            uint16_t q[4];Troncon s;memcpy(q,&b[i*0x20],8);memcpy(&s.large,&b[i*0x20+8],4);
            // 60 m : aucune liaison du jeu n'est plus longue, au-delà c'est une lecture faite pendant un changement de zone.
            if (point(q[0],q[1],s.a) && point(q[2],q[3],s.b) && s.large>0 && s.large<60 && std::hypot(s.a.x-s.b.x,s.a.y-s.b.y)<60) r.push_back(s);
        }
    }
    return r;
}
// Le prochain tournant de l'itinéraire : sens -1 gauche, 1 droite, 0 aucun ; distance en mètres.
struct Virage { int sens=0;float dist=0,s=0;size_t i=0; };   // s : sa place depuis le début de l'itinéraire ; i : le point où l'on tourne
// Où en est la voiture sur l'itinéraire : le point du trait le plus près d'elle, et son tronçon. Le jeu fait partir le trait un peu derrière elle.
// Au-delà de 300 m on ne cherche plus ; et si le trait repasse au même endroit, c'est le premier passage qui compte ; d'un tronçon au suivant, en revanche, on glisse sans attendre.
struct Avancement { Lieu p{};size_t i=0;float s=0; };   // s : mètres faits depuis le début du trait
inline Avancement avancement(const std::vector<Lieu>& r,Lieu v) {
    Avancement a;if (!r.empty()) a.p=r[0];float mieux=1e9f,fait=0;
    for (size_t i=0;i+1<r.size() && fait<300;i++) {
        const float x=r[i+1].x-r[i].x,y=r[i+1].y-r[i].y,l=x*x+y*y,t=l>0 ? std::clamp(((v.x-r[i].x)*x+(v.y-r[i].y)*y)/l,0.f,1.f) : 0;const Lieu p{r[i].x+t*x,r[i].y+t*y};
        const float d=std::hypot(p.x-v.x,p.y-v.y);if (d<(i<=a.i+1 ? mieux : mieux-2)) mieux=d,a={p,i,fait+t*std::sqrt(l)};fait+=std::sqrt(l);
    }
    return a;
}
// Le trajet du jeu passe d'un croisement à l'autre en ligne droite : pour le dessiner, chaque coin devient une courbe. Elle s'écarte du coin de 5 m au plus, pour rester sur la route : un virage doux est donc arrondi de plus loin qu'un angle droit.
inline std::vector<Lieu> arrondir(const std::vector<Lieu>& r) {
    std::vector<Lieu> b0,p,o;for (auto& q:r) if (b0.empty() || std::hypot(q.x-b0.back().x,q.y-b0.back().y)>1.5f) b0.push_back(q);if (b0.size()<3) return b0;
    // Les points qui s'écartent de moins de 2 m de la ligne sont du bruit : sans eux, les courbes ont la place de s'arrondir (Douglas-Peucker, sans récursion).
    std::vector<char> sert(b0.size(),0);sert.front()=sert.back()=1;std::vector<std::pair<size_t,size_t>> pile{{0,b0.size()-1}};
    while (!pile.empty()) {
        const auto [i,j]=pile.back();pile.pop_back();const Lieu a=b0[i],d{b0[j].x-a.x,b0[j].y-a.y};const float l=d.x*d.x+d.y*d.y;float pire=2;size_t m=0;
        for (size_t k=i+1;k<j;k++) { const float x=b0[k].x-a.x,y=b0[k].y-a.y,t=l>0 ? std::clamp((x*d.x+y*d.y)/l,0.f,1.f) : 0,e=std::hypot(x-t*d.x,y-t*d.y);if (e>pire) pire=e,m=k; }
        if (m) sert[m]=1,pile.push_back({i,m}),pile.push_back({m,j});
    }
    for (size_t i=0;i<b0.size();i++) if (sert[i]) p.push_back(b0[i]);if (p.size()<3) return p;
    o.push_back(p[0]);for (size_t i=1;i+1<p.size();i++) {
        const Lieu a=p[i-1],b=p[i],c=p[i+1];const float la=std::hypot(a.x-b.x,a.y-b.y),lc=std::hypot(c.x-b.x,c.y-b.y),m=std::hypot((c.x-b.x)/lc-(b.x-a.x)/la,(c.y-b.y)/lc-(b.y-a.y)/la)/2,rayon=min(10/max(m,.01f),60.f),u=min(rayon/la,.5f),v=min(rayon/lc,.5f);const Lieu A{b.x+(a.x-b.x)*u,b.y+(a.y-b.y)*u},C{b.x+(c.x-b.x)*v,b.y+(c.y-b.y)*v};
        for (int k=0;k<=6;k++) { const float t=k/6.f,s=1-t;o.push_back({s*s*A.x+2*s*t*b.x+t*t*C.x,s*s*A.y+2*s*t*b.y+t*t*C.y}); }
    }
    o.push_back(p.back());return o;
}
// Le premier virage après `depuis` mètres d'itinéraire. Chaque carrefour est jugé sur les 15 m d'avant et d'après, et placé là où il tourne le plus : l'annonce ne dépend ni de la voiture ni du découpage du tracé.
inline Virage virage(const std::vector<Lieu>& r,float depuis=0) {
    if (r.size()<3) return {};std::vector<float> s(r.size(),0.f);for (size_t i=1;i<r.size();i++) s[i]=s[i-1]+std::hypot(r[i].x-r[i-1].x,r[i].y-r[i-1].y);
    auto lieu=[&](size_t i,float m) { m=std::clamp(m,0.f,s.back());while (i>0 && s[i]>m) i--;while (i+2<r.size() && s[i+1]<m) i++;const float l=s[i+1]-s[i],t=l>0 ? (m-s[i])/l : 0;return Lieu{r[i].x+(r[i+1].x-r[i].x)*t,r[i].y+(r[i+1].y-r[i].y)*t}; };
    Virage v;float fort=0;
    for (size_t i=1;i+1<r.size();i++) {
        if (v.sens && s[i]>v.s+15) { if (v.s>depuis) break;v={};fort=0; }
        const Lieu a=lieu(i,s[i]-15),c=lieu(i,s[i]+15);const float ax=r[i].x-a.x,ay=r[i].y-a.y,cx=c.x-r[i].x,cy=c.y-r[i].y;
        if (std::hypot(ax,ay)<1 || std::hypot(cx,cy)<1 ) continue;const float seuil=max(s[i+1]-s[i],s[i]-s[i-1])>60 ? 1.f : .6f;   // plus de 60 m : des points ont été sautés, une longue courbe ressemble à un coin
        const float t=std::atan2(ax*cy-ay*cx,ax*cx+ay*cy);if (std::fabs(t)>max(seuil,fort)) fort=std::fabs(t),v={t>0 ? -1 : 1,0,s[i],i};
    }
    if (!v.sens || v.s<=depuis) return {};v.dist=v.s-depuis;return v;
}
// Le virage à annoncer, d'une image à l'autre : une fois passé, il ne revient plus, même si la voiture semble reculer d'un mètre dans le carrefour.
struct Guide {
    Lieu dit{},passe{};float reste=0;bool a=false,p=false;
    Virage suivre(const std::vector<Lieu>& r,Lieu v) {
        const float s=avancement(r,v).s;auto w=virage(r,s);auto ici=[&](Lieu q) { return w.sens && std::hypot(r[w.i].x-q.x,r[w.i].y-q.y)<12; };
        if (p && std::hypot(v.x-passe.x,v.y-passe.y)>40) p=false;
        if (p && ici(passe)) { w=virage(r,w.s);if (w.sens) w.dist=w.s-s; }
        if (a && reste<8 && !ici(dit)) passe=dit,p=true;
        a=w.sens!=0;if (a) dit=r[w.i],reste=w.dist;return w;
    }
};
