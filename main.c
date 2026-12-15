/*
 * SIMULASI LABORATORIUM EKSPERIMEN TERMAL
 * Algoritmalar ve Programlama - Proje Odevi
 *
 * Kompilasi:
 * gcc -std=c11 -Wall -Wextra -pedantic main.c -o laboratuvar
 *
 * Catatan: Program C konsol tabanlidir. Malzeme verileri ve formuller
 * proje dokumanindaki siraya ve degerlere gore duzenlenmistir.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <math.h>

#define MALZEME_SAYISI 8
#define SU_ozgul_isi 4186.0
#define SATIR_UZUNLUGU 256

const char *malzemeler[MALZEME_SAYISI] = {
    "Aluminyum", "Bakir", "Demir", "Gumus",
    "Altin", "Kursun", "Titanyum", "Cam"
};

const double ozgulIsi[MALZEME_SAYISI] = {
    900.0, 385.0, 450.0, 235.0, 129.0, 128.0, 523.0, 840.0
};

const double ozkutle[MALZEME_SAYISI] = {
    2700.0, 8960.0, 7870.0, 10490.0,
    19300.0, 11340.0, 4510.0, 2500.0
};

const double uzamaKatsayisi[MALZEME_SAYISI] = {
    23e-6, 17e-6, 12e-6, 19e-6,
    14e-6, 29e-6, 8.6e-6, 9e-6
};

const double isiIletkenligi[MALZEME_SAYISI] = {
    237.0, 401.0, 80.0, 429.0, 318.0, 35.0, 22.0, 1.0
};

static void satirTemizle(void) {
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF) {
        /* Satirin kalanini temizle. */
    }
}

static void metinOku(const char *istem, char *hedef, size_t boyut) {
    printf("%s", istem);
    if (fgets(hedef, (int)boyut, stdin) == NULL) {
        hedef[0] = '\0';
        return;
    }
    if (strchr(hedef, '\n') == NULL) {
        satirTemizle();
    } else {
        hedef[strcspn(hedef, "\n")] = '\0';
    }
}

static double sayiOku(const char *istem) {
    char satir[SATIR_UZUNLUGU];
    char *son;
    double deger;

    for (;;) {
        printf("%s", istem);
        if (fgets(satir, sizeof(satir), stdin) == NULL) {
            printf("\nGirdi okunamadi. Program sonlandiriliyor.\n");
            exit(EXIT_FAILURE);
        }

        errno = 0;
        deger = strtod(satir, &son);

        while (*son == ' ' || *son == '\t' || *son == '\r' || *son == '\n') {
            son++;
        }

        if (son == satir || *son != '\0' || errno == ERANGE || !isfinite(deger)) {
            printf("Hatali giris! Lutfen gecerli bir sayi giriniz.\n");
            continue;
        }
        return deger;
    }
}

static double negatifOlmayanOku(const char *istem) {
    double deger = sayiOku(istem);
    /* Proje kurali: negatif fiziksel buyuklukler ternary ile pozitife cevrilir. */
    deger = (deger < 0.0) ? -deger : deger;
    return deger;
}

static int secimOku(void) {
    char satir[SATIR_UZUNLUGU];
    char *son;
    long secim;

    for (;;) {
        printf("\nDeney seciminiz (0-9): ");
        if (fgets(satir, sizeof(satir), stdin) == NULL) {
            return 0;
        }
        errno = 0;
        secim = strtol(satir, &son, 10);
        while (*son == ' ' || *son == '\t' || *son == '\r' || *son == '\n') {
            son++;
        }
        if (son == satir || *son != '\0' || errno == ERANGE ||
            secim < 0 || secim > 9) {
            printf("Gecersiz secim! 0 ile 9 arasinda bir deger giriniz.\n");
            continue;
        }
        return (int)secim;
    }
}

static double *sonucDizisiOlustur(void) {
    double *sonuclar = (double *)malloc(MALZEME_SAYISI * sizeof(double));
    if (sonuclar == NULL) {
        printf("Bellek ayirma hatasi! Deney gerceklestirilemedi.\n");
    }
    return sonuclar;
}

static void enBuyukEnKucuk(const double *sonuclar, int n,
                           int *maxIndis, int *minIndis) {
    int i;
    *maxIndis = 0;
    *minIndis = 0;

    for (i = 1; i < n; i++) {
        if (*(sonuclar + i) > *(sonuclar + *maxIndis)) {
            *maxIndis = i;
        }
        if (*(sonuclar + i) < *(sonuclar + *minIndis)) {
            *minIndis = i;
        }
    }
}

static void sonucYaz(const double *sonuclar, const char *birim,
                     const char *sembol, int ondalik) {
    int i, maxIndis, minIndis;
    char bicim[32];

    for (i = 0; i < MALZEME_SAYISI; i++) {
        printf("%-12s : %s = %.*f %s\n",
               *(malzemeler + i), sembol, ondalik,
               *(sonuclar + i), birim);
    }

    enBuyukEnKucuk(sonuclar, MALZEME_SAYISI, &maxIndis, &minIndis);
    (void)bicim;
    printf("-----------------------------------------------\n");
    printf("En yuksek : %s (%.2f %s)\n",
           *(malzemeler + maxIndis), *(sonuclar + maxIndis), birim);
    printf("En dusuk  : %s (%.2f %s)\n",
           *(malzemeler + minIndis), *(sonuclar + minIndis), birim);
}

static void tutanakBaslik(const char *ad, const char *sicil,
                          int deneyNo, const char *deneyAdi) {
    printf("\n========== DENEY TUTANAGI ==========\n");
    printf("Muhendis : %s\n", ad);
    printf("Sicil No : %s\n", sicil);
    printf("Deney %d : %s\n", deneyNo, deneyAdi);
    printf("-----------------------------------------------\n");
}

/* 1. Isı miktari: Q = m * c * deltaT */
static int isiMiktariDeneyi(const char *ad, const char *sicil) {
    double m = negatifOlmayanOku("Cismin kutlesi m (kg): ");
    double deltaT = sayiOku("Sicaklik degisimi DeltaT (C): ");
    double *sonuclar = sonucDizisiOlustur();
    int i;

    if (sonuclar == NULL) return 0;
    for (i = 0; i < MALZEME_SAYISI; i++)
        *(sonuclar + i) = m * (*(ozgulIsi + i)) * deltaT;

    tutanakBaslik(ad, sicil, 1, "Isi Miktari Deneyi");
    printf("Girdiler: m = %.2f kg, DeltaT = %.2f C\n", m, deltaT);
    sonucYaz(sonuclar, "J", "Q", 2);
    if (deltaT < 0.0)
        printf("Yorum: Cisim isi verdi.\n");
    else if (deltaT > 0.0)
        printf("Yorum: Cisim isi aldi.\n");
    else
        printf("Yorum: Sicaklik degismedigi icin isi alisverisi yoktur.\n");
    free(sonuclar);
    return 1;
}

/* 2. Sicaklik degisimi: deltaT = Q / (m * c) */
static int sicaklikDegisimiDeneyi(const char *ad, const char *sicil) {
    double Q = sayiOku("Cisme verilen isi Q (J): ");
    double m;
    double *sonuclar;
    int i;

    do {
        m = negatifOlmayanOku("Cismin kutlesi m (kg, sifirdan buyuk): ");
        if (m == 0.0) printf("Kutle sifir olamaz. Yeniden giriniz.\n");
    } while (m == 0.0);

    sonuclar = sonucDizisiOlustur();
    if (sonuclar == NULL) return 0;
    for (i = 0; i < MALZEME_SAYISI; i++)
        *(sonuclar + i) = Q / (m * (*(ozgulIsi + i)));

    tutanakBaslik(ad, sicil, 2, "Sicaklik Degisimi Deneyi");
    printf("Girdiler: Q = %.2f J, m = %.2f kg\n", Q, m);
    sonucYaz(sonuclar, "C", "DeltaT", 2);
    printf("Yorum: Pozitif sonuc isinma, negatif sonuc soguma anlamina gelir.\n");
    free(sonuclar);
    return 1;
}

/* 3. Kutle: m = rho * V */
static int kutleOlcumDeneyi(const char *ad, const char *sicil) {
    double V = negatifOlmayanOku("Numune hacmi V (m^3): ");
    double *sonuclar = sonucDizisiOlustur();
    int i;

    if (sonuclar == NULL) return 0;
    for (i = 0; i < MALZEME_SAYISI; i++)
        *(sonuclar + i) = (*(ozkutle + i)) * V;

    tutanakBaslik(ad, sicil, 3, "Kutle Olcum Deneyi");
    printf("Girdi: V = %.2f m^3\n", V);
    sonucYaz(sonuclar, "kg", "m", 2);
    printf("Yorum: Ayni hacimde yogunlugu buyuk olan malzemenin kutlesi daha fazladir.\n");
    free(sonuclar);
    return 1;
}

/* 4. Isi sigasi: C = rho * V * c */
static int isiSigasiDeneyi(const char *ad, const char *sicil) {
    double V = negatifOlmayanOku("Numune hacmi V (m^3): ");
    double *sonuclar = sonucDizisiOlustur();
    int i;

    if (sonuclar == NULL) return 0;
    for (i = 0; i < MALZEME_SAYISI; i++) {
        double m = (*(ozkutle + i)) * V;
        *(sonuclar + i) = m * (*(ozgulIsi + i));
    }

    tutanakBaslik(ad, sicil, 4, "Isi Sigasi Deneyi");
    printf("Girdi: V = %.2f m^3\n", V);
    sonucYaz(sonuclar, "J/K", "C", 2);
    printf("Yorum: Isi sigasi buyuk numunenin sicakligini degistirmek icin daha fazla isi gerekir.\n");
    free(sonuclar);
    return 1;
}

/* 5. Boyca uzama: deltaL = L0 * alpha * deltaT */
static int boycaUzamaDeneyi(const char *ad, const char *sicil) {
    double L0 = negatifOlmayanOku("Cubugun ilk boyu L0 (m): ");
    double deltaT = sayiOku("Sicaklik degisimi DeltaT (C): ");
    double *sonuclar = sonucDizisiOlustur();
    int i;

    if (sonuclar == NULL) return 0;
    for (i = 0; i < MALZEME_SAYISI; i++)
        *(sonuclar + i) = L0 * (*(uzamaKatsayisi + i)) * deltaT * 1000.0;

    tutanakBaslik(ad, sicil, 5, "Boyca Uzama Deneyi");
    printf("Girdiler: L0 = %.2f m, DeltaT = %.2f C\n", L0, deltaT);
    for (i = 0; i < MALZEME_SAYISI; i++) {
        double deltaLMetre = (*(sonuclar + i)) / 1000.0;
        printf("%-12s : DeltaL = %8.2f mm, Son boy L = %.6f m\n",
               *(malzemeler + i), *(sonuclar + i), L0 + deltaLMetre);
    }
    sonucYaz(sonuclar, "mm", "DeltaL", 2);
    printf("Yorum: Pozitif DeltaL uzama, negatif DeltaL kisalma belirtir.\n");
    free(sonuclar);
    return 1;
}

/* 6. Hacimce genlesme: deltaV = V0 * 3 * alpha * deltaT */
static int hacimGenlesmeDeneyi(const char *ad, const char *sicil) {
    double V0 = negatifOlmayanOku("Cismin ilk hacmi V0 (m^3): ");
    double deltaT = sayiOku("Sicaklik degisimi DeltaT (C): ");
    double *sonuclar = sonucDizisiOlustur();
    int i;

    if (sonuclar == NULL) return 0;
    for (i = 0; i < MALZEME_SAYISI; i++)
        *(sonuclar + i) = V0 * 3.0 * (*(uzamaKatsayisi + i)) * deltaT * 1e6;

    tutanakBaslik(ad, sicil, 6, "Hacimce Genlesme Deneyi");
    printf("Girdiler: V0 = %.2f m^3, DeltaT = %.2f C\n", V0, deltaT);
    sonucYaz(sonuclar, "cm^3", "DeltaV", 2);
    printf("Yorum: Izotrop katilarda hacimsel genlesme katsayisi yaklasik 3 alfa alinir.\n");
    free(sonuclar);
    return 1;
}

/* 7. Isi iletimi: P = k * A * (T1 - T2) / d */
static int isiIletimiDeneyi(const char *ad, const char *sicil) {
    double A = negatifOlmayanOku("Levha alani A (m^2): ");
    double d;
    double T1, T2;
    double *sonuclar;
    int i;

    do {
        d = negatifOlmayanOku("Levha kalinligi d (m, sifirdan buyuk): ");
        if (d == 0.0) printf("Kalinlik sifir olamaz. Yeniden giriniz.\n");
    } while (d == 0.0);

    T1 = sayiOku("Sicak taraf sicakligi T1 (C): ");
    T2 = sayiOku("Soguk taraf sicakligi T2 (C): ");
    sonuclar = sonucDizisiOlustur();
    if (sonuclar == NULL) return 0;

    for (i = 0; i < MALZEME_SAYISI; i++)
        *(sonuclar + i) = (*(isiIletkenligi + i)) * A * (T1 - T2) / d;

    tutanakBaslik(ad, sicil, 7, "Isi Iletimi Deneyi");
    printf("Girdiler: A = %.2f m^2, d = %.2f m, T1 = %.2f C, T2 = %.2f C\n",
           A, d, T1, T2);
    sonucYaz(sonuclar, "W", "P", 2);
    printf("Yorum: Isaret sicak taraf ile soguk taraf arasindaki isi akis yonunu gosterir.\n");
    free(sonuclar);
    return 1;
}

/* 8. Isitici suresi: t = m * c * deltaT / P */
static int isiticiSuresiDeneyi(const char *ad, const char *sicil) {
    double m = negatifOlmayanOku("Cismin kutlesi m (kg): ");
    double deltaT;
    double P;
    double *sonuclar;
    int i;

    do {
        deltaT = sayiOku("Istenen sicaklik artisi DeltaT (C, negatif olamaz): ");
        if (deltaT < 0.0) printf("Isitici sogutma yapamaz. Pozitif veya sifir giriniz.\n");
    } while (deltaT < 0.0);

    do {
        P = negatifOlmayanOku("Isiticinin gucu P (W, sifirdan buyuk): ");
        if (P == 0.0) printf("Guc sifir olamaz. Yeniden giriniz.\n");
    } while (P == 0.0);

    sonuclar = sonucDizisiOlustur();
    if (sonuclar == NULL) return 0;
    for (i = 0; i < MALZEME_SAYISI; i++)
        *(sonuclar + i) = (m * (*(ozgulIsi + i)) * deltaT) / P;

    tutanakBaslik(ad, sicil, 8, "Isitici Suresi Deneyi");
    printf("Girdiler: m = %.2f kg, DeltaT = %.2f C, P = %.2f W\n", m, deltaT, P);
    for (i = 0; i < MALZEME_SAYISI; i++) {
        double toplamSaniye = *(sonuclar + i);
        long dakika = (long)(toplamSaniye / 60.0);
        double saniye = toplamSaniye - (double)(dakika * 60L);
        printf("%-12s : t = %.2f s (%ld dakika : %05.2f saniye)\n",
               *(malzemeler + i), toplamSaniye, dakika, saniye);
    }
    sonucYaz(sonuclar, "s", "t", 2);
    printf("Yorum: Isitici gucu arttikca ayni sicaklik artisi icin gereken sure azalir.\n");
    free(sonuclar);
    return 1;
}

/* 9. Isil denge: Tson = (m1*c*T1 + m2*csu*T2) / (m1*c + m2*csu) */
static int isilDengeDeneyi(const char *ad, const char *sicil) {
    double m1, T1, m2, T2;
    double *sonuclar;
    int i;

    do {
        m1 = negatifOlmayanOku("Malzeme kutlesi m1 (kg): ");
        T1 = sayiOku("Malzemenin ilk sicakligi T1 (C): ");
        m2 = negatifOlmayanOku("Su kutlesi m2 (kg): ");
        T2 = sayiOku("Suyun ilk sicakligi T2 (C): ");
        if (m1 == 0.0 && m2 == 0.0)
            printf("m1 ve m2 ayni anda sifir olamaz. Degerleri yeniden giriniz.\n");
    } while (m1 == 0.0 && m2 == 0.0);

    sonuclar = sonucDizisiOlustur();
    if (sonuclar == NULL) return 0;
    for (i = 0; i < MALZEME_SAYISI; i++) {
        double pay = m1 * (*(ozgulIsi + i)) * T1 + m2 * SU_ozgul_isi * T2;
        double payda = m1 * (*(ozgulIsi + i)) + m2 * SU_ozgul_isi;
        *(sonuclar + i) = pay / payda;
    }

    tutanakBaslik(ad, sicil, 9, "Isil Denge (Kalorimetre) Deneyi");
    printf("Girdiler: m1 = %.2f kg, T1 = %.2f C, m2 = %.2f kg, T2 = %.2f C\n",
           m1, T1, m2, T2);
    sonucYaz(sonuclar, "C", "Tson", 2);

    if (T1 > T2)
        printf("Yorum: Malzeme isi verdi, su isi aldi.\n");
    else if (T1 < T2)
        printf("Yorum: Malzeme isi aldi, su isi verdi.\n");
    else
        printf("Yorum: Isi alisverisi olmadi.\n");

    free(sonuclar);
    return 1;
}

static void menuYaz(void) {
    printf("\n============== DENEY MENUSU ==============\n");
    printf("1. Isi Miktari Deneyi\n");
    printf("2. Sicaklik Degisimi Deneyi\n");
    printf("3. Kutle Olcum Deneyi\n");
    printf("4. Isi Sigasi Deneyi\n");
    printf("5. Boyca Uzama Deneyi\n");
    printf("6. Hacimce Genlesme Deneyi\n");
    printf("7. Isi Iletimi Deneyi\n");
    printf("8. Isitici Suresi Deneyi\n");
    printf("9. Isil Denge (Kalorimetre) Deneyi\n");
    printf("0. Programdan Cikis\n");
    printf("==========================================\n");
}

int main(void) {
    char muhendisAdi[100];
    char sicilNo[50];
    int secim;
    int tamamlananDeney = 0;
    int devam = 1;

    printf("============================================\n");
    printf("     TERMAL DENEY LABORATUVAR SIMULASYONU\n");
    printf("============================================\n");
    metinOku("Muhendisin adi ve soyadi: ", muhendisAdi, sizeof(muhendisAdi));
    metinOku("Laboratuvar sicil numarasi: ", sicilNo, sizeof(sicilNo));

    while (devam) {
        menuYaz();
        secim = secimOku();

        switch (secim) {
            case 0:
                devam = 0;
                break;
            case 1: tamamlananDeney += isiMiktariDeneyi(muhendisAdi, sicilNo); break;
            case 2: tamamlananDeney += sicaklikDegisimiDeneyi(muhendisAdi, sicilNo); break;
            case 3: tamamlananDeney += kutleOlcumDeneyi(muhendisAdi, sicilNo); break;
            case 4: tamamlananDeney += isiSigasiDeneyi(muhendisAdi, sicilNo); break;
            case 5: tamamlananDeney += boycaUzamaDeneyi(muhendisAdi, sicilNo); break;
            case 6: tamamlananDeney += hacimGenlesmeDeneyi(muhendisAdi, sicilNo); break;
            case 7: tamamlananDeney += isiIletimiDeneyi(muhendisAdi, sicilNo); break;
            case 8: tamamlananDeney += isiticiSuresiDeneyi(muhendisAdi, sicilNo); break;
            case 9: tamamlananDeney += isilDengeDeneyi(muhendisAdi, sicilNo); break;
            default: /* secimOku araligi zaten kontrol eder. */ break;
        }
    }

    printf("\n============= OTURUM OZETI =============\n");
    printf("Muhendis : %s\n", muhendisAdi);
    printf("Sicil No : %s\n", sicilNo);
    printf("Tamamlanan deney sayisi: %d\n", tamamlananDeney);
    printf("Laboratuvar oturumu sona erdi. Iyi gunler!\n");
    printf("=========================================\n");

    return 0;
}
