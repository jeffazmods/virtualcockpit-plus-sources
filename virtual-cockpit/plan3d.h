#pragma once
#include <algorithm>
#include <cmath>
#include <emmintrin.h>
#include "dessin.h"
// Les 4 coins du compteur à l'écran, en pixels : haut gauche, haut droit, bas droit, bas gauche.
struct Coins { float x[4]{},y[4]{};float g() const { return *std::min_element(x,x+4); }float h() const { return *std::min_element(y,y+4); }float l() const { return *std::max_element(x,x+4)-g(); }float t() const { return *std::max_element(y,y+4)-h(); } };
// La place du compteur à l'instant voulu : le jeu en donne une par image calculée, on glisse de l'une à l'autre.
struct Suivi {
    struct Pas { double t;Coins q; };Pas p[8];int n=0;double rythme=.033;
    void vider() { n=0; }
    void noter(double t,const Coins& q) {
        if (n) { double d=t-p[n-1].t;if (d<=0) return;if (d>.25) n=0;else rythme+=(std::clamp(d,.004,.1)-rythme)*.1; }
        if (n==8) { std::copy(p+1,p+8,p);n--; }p[n++]={t,q};
    }
    Coins a(double t) const {
        if (!n) return {};if (t<=p[0].t) return p[0].q;
        for (int i=1;i<n;i++) if (t<p[i].t) { float k=float((t-p[i-1].t)/(p[i].t-p[i-1].t));Coins q;for (int j=0;j<4;j++) q.x[j]=p[i-1].q.x[j]+(p[i].q.x[j]-p[i-1].q.x[j])*k,q.y[j]=p[i-1].q.y[j]+(p[i].q.y[j]-p[i-1].q.y[j])*k;return q; }
        return p[n-1].q;
    }
};
// Vrai si la forme, ramenée au rectangle qui l'entoure, a changé de plus d'un tiers de pixel.
inline bool autreForme(const Coins& a,const Coins& b) {
    float l=b.l(),t=b.t(),x=max(a.l(),1.f),y=max(a.t(),1.f);for (int i=0;i<4;i++) if (std::fabs((a.x[i]-a.g())/x*l-(b.x[i]-b.g()))>.33f || std::fabs((a.y[i]-a.h())/y*t-(b.y[i]-b.h()))>.33f) return true;return false;
}
// Déforme l'image du cockpit pour la coucher sur ces 4 coins. Le résultat couvre exactement le rectangle qui les entoure.
inline Vue coucher(const Vue& s,const Coins& c,int L,int H) {
    Vue v;float l=c.l(),t=c.t();if (s.l<2 || s.h<2 || l<1 || t<1) return v;double X[4],Y[4];for (int i=0;i<4;i++) X[i]=(c.x[i]-c.g())/l,Y[i]=(c.y[i]-c.h())/t;
    double a=X[1]-X[2],b=X[3]-X[2],e=X[0]-X[1]+X[2]-X[3],p=Y[1]-Y[2],q=Y[3]-Y[2],f=Y[0]-Y[1]+Y[2]-Y[3],d=a*q-b*p;if (std::fabs(d)<1e-6) return v;
    double g=(e*q-b*f)/d,h=(a*f-e*p)/d,m[9]{X[1]-X[0]+g*X[1],X[3]-X[0]+h*X[3],X[0],Y[1]-Y[0]+g*Y[1],Y[3]-Y[0]+h*Y[3],Y[0],g,h,1};
    double n[9]{m[4]*m[8]-m[5]*m[7],m[2]*m[7]-m[1]*m[8],m[1]*m[5]-m[2]*m[4],m[5]*m[6]-m[3]*m[8],m[0]*m[8]-m[2]*m[6],m[2]*m[3]-m[0]*m[5],m[3]*m[7]-m[4]*m[6],m[1]*m[6]-m[0]*m[7],m[0]*m[4]-m[1]*m[3]};
    v.l=L;v.h=H;v.rgba.assign(size_t(L)*H*4,0);
    const __m128i zero=_mm_setzero_si128(),demi=_mm_set1_epi16(64);
    for (int y=0;y<H;y++) {
        double j=(y+.5)/H,i0=.5/L,U0=(n[0]*i0+n[1]*j+n[2])*s.l,K0=(n[3]*i0+n[4]*j+n[5])*s.h,W0=n[6]*i0+n[7]*j+n[8],dU=n[0]/L*s.l,dK=n[3]/L*s.h,dW=n[6]/L;auto z=&v.rgba[size_t(y)*L*4];
        // La vraie division tous les 16 points, une droite entre les deux : même image, trois fois moins de calcul.
        auto en=[&](int x,double& u,double& k) { double w=W0+dW*x;if (std::fabs(w)<1e-9) return false;u=(U0+dU*x)/w-.5;k=(K0+dK*x)/w-.5;return std::fabs(u)<1e5 && std::fabs(k)<1e5; };
        const int mu=(s.l-1)*32768,mk=(s.h-1)*32768;
        for (int x0=0;x0<L;x0+=16) { double u0,k0,u1,k1;if (!en(x0,u0,k0) || !en(x0+16,u1,k1) || max(u0,u1)<0 || max(k0,k1)<0 || min(u0,u1)>=s.l-1 || min(k0,k1)>=s.h-1) continue;
        const double f=32768;int64_t u=int64_t(u0*f),k=int64_t(k0*f);const int64_t du=int64_t((u1-u0)*f/16),dk=int64_t((k1-k0)*f/16);
        for (int x=x0;x<min(x0+16,L);x++,u+=du,k+=dk) {
            if (u<0 || k<0 || u>=mu || k>=mk) continue;
            int U=int(u>>15),K=int(k>>15);short fu=short((u>>8)&127),fk=short((k>>8)&127);auto o=&s.rgba[(size_t(K)*s.l+U)*4];
            __m128i a0=_mm_unpacklo_epi8(_mm_loadl_epi64((const __m128i*)o),zero),b0=_mm_unpacklo_epi8(_mm_loadl_epi64((const __m128i*)(o+size_t(s.l)*4)),zero),vk=_mm_set1_epi16(fk),vu=_mm_set1_epi16(fu);
            __m128i c0=_mm_add_epi16(a0,_mm_srai_epi16(_mm_add_epi16(_mm_mullo_epi16(_mm_sub_epi16(b0,a0),vk),demi),7)),e0=_mm_srli_si128(c0,8);
            c0=_mm_add_epi16(c0,_mm_srai_epi16(_mm_add_epi16(_mm_mullo_epi16(_mm_sub_epi16(e0,c0),vu),demi),7));*(int*)(z+x*4)=_mm_cvtsi128_si32(_mm_packus_epi16(c0,zero));
        } }
    }
    return v;
}
