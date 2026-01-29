//Bartłomiej Borkowicz 479120
/*DDZIAŁANIE PROGRAMU
Cel:
    Stworzenie rekruncejnyego zapisu liczb, które mogą osiągać niewyobrażalnie duże wartości.
    Na tych liczbach będzie można wykonywać operacje mnożenia, dodawania i 2^[liczba]
Skrótowe działanie programu:
    Postać liczb:
    - Liczba Kolosalna jest reprezentowana jako suma potęg 2. 
    
    Co pozwala operować na tych liczbach:
    - Zaimpletowaliśmy operacje dotyczące Stosu, (takie jak na zajęciach).
    Stos zachowuje się jak akumulator kalkulatora - przechowuje liczby kolosalne, 
    na których będziemy operować.
    
    Jakie operacje: 
    - mnożenie, dodawanie, 2^[liczba], normalizacja. 
    Program wczyta z pliku wejściowego znaki: + (dodaj), * (mnóż), ^ (potęga 2^x), : (duplikuj),
    . (wypisz i usuń ze stosu), oraz wczyta zapis liczby kolosalnej
    
    Normalizacja:
    - Najważniejsza część programu - zapisuje ona dowolną liczbę kolosalną w postaci kanonicznej
    
    Możliwe problemy:
    - W pliku wejściowym znajdą się inne znaki niż 1, 0, +, ., ^, :, *
    
    Uwaga: NULL odpowiada 0
*/

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

// Deklaracje typów, później będą odpowiednio zdefiniowane
typedef struct Kolosalna Kolosalna;
typedef struct Stos Stos;

// zgodnie z gramatyką zadania
struct Kolosalna {
    Kolosalna *pierwsza_cyfra; // Wykładnik
    Kolosalna *nastepna;       // Kolejna "cyfra"
};

// za pomocą stosu będziemy wykonywać operacje, o których jest mowa w zadaniu
struct Stos {
    Kolosalna *liczba;
    Stos *nast;
};

// Globalny wierzchołek stosu, potrzebny do sprawnego korzystania z funckji
Stos *Top = NULL;

// Deklaracje funckcji, później będą odpowiednio zdefiniowane
Kolosalna* stworz_wezel(void);
Kolosalna* kopiuj_kolosalna(Kolosalna *k);
void usun_kolosalna(Kolosalna *k);
Kolosalna* normalizuj(Kolosalna *k);
Kolosalna* sortuj(Kolosalna *k);
int porownaj(Kolosalna *a, Kolosalna *b);
Kolosalna* dodaj(Kolosalna *a, Kolosalna *b);
Kolosalna* mnoz(Kolosalna *a, Kolosalna *b);
Kolosalna* potega2(Kolosalna *x);

// funckje, które obsługują stos
// zauważmy, że dzięki temu że Top jest na wierzchu to funckje push i pop są O(1)

/*
push() dodaje na wierzch stosu liczbę kolosalną
*/
void push(Kolosalna *k) {
    Stos *nowy = malloc(sizeof(Stos));
    if (!nowy) exit(1); // dla bezpieczeństwa (jeśli zabraknie nam pamięci)
    nowy->liczba = k;
    nowy->nast = Top;
    Top = nowy;
}

/*
pop() usuwa ze stosu węzeł, który znajduje się na wierzchu i zwraca
liczbę kolosalną, którą ten węzeł przechowywał
*/
Kolosalna* pop(void) {
    if (!Top) return NULL;
    Stos *temp = Top;
    Kolosalna *k = temp->liczba;
    Top = Top->nast;
    free(temp);
    return k;
}

// funkcje dotyczące pamięci. Pamięć zaalokowaną przez kopiuj_kolosalna i stworz_wezel
// trzeba ostatecznie zwolnić za pomocą usun_kolosalna, aby uniknąć wycieków.

/*
stworz_wezel() alokuje pamięc dla nowego węzła
*/
Kolosalna* stworz_wezel(void) {
    Kolosalna *n = malloc(sizeof(Kolosalna));
    if (!n) exit(1); // dla bezpieczeństwa (jeśli zabraknie pamięci)
    n->pierwsza_cyfra = NULL;
    n->nastepna = NULL;
    return n;
}

/*
kopiuj_kolosalna(Kolosalna *k) kopiuje i zwraca liczbę kolosalną k
(oryginalnej k nie rusza!), przydatna będzie przy operacji :
*/
Kolosalna* kopiuj_kolosalna(Kolosalna *k) {
    if (!k) return NULL;
    Kolosalna *nowa = stworz_wezel();
    nowa->pierwsza_cyfra = kopiuj_kolosalna(k->pierwsza_cyfra);
    nowa->nastepna = kopiuj_kolosalna(k->nastepna);
    return nowa;
}

/*
usun_kolosalna(Kolosalna *k) zwalnia całą pamięć zajmowaną przez daną liczbę kolosalną
*/
void usun_kolosalna(Kolosalna *k) {
    if (!k) return;
    usun_kolosalna(k->pierwsza_cyfra);
    usun_kolosalna(k->nastepna);
    free(k);
}

// funkcje, które wykonują operacje

/*
porownaj(Kolosalna *a, Kolosalna *b)
porównuje 2 liczby kolosalne,
zwraca 0, gdy a == b
zwraca 1, gdy a > b
zwraca -1, gdy a < b
*/
int porownaj(Kolosalna *a, Kolosalna *b) {
    if (a == b) return 0;
    if (!a) return -1;
    if (!b) return 1;
    //najpierw porównujemy najbardziej znaczące wykładniki
    int res = porownaj(a->pierwsza_cyfra, b->pierwsza_cyfra);
    if (res != 0) return res;
    //jeśli są takie same poróównujemy kolejne
    return porownaj(a->nastepna, b->nastepna);
}

/*
wstaw_posortowane() to funkcja pomocnicza do sortowania przez wstawianie.
Wstawia element el do posortowanej malejąco listy.
Utrzymuje porządek malejący wykładników.
*/
Kolosalna* wstaw_posortowane(Kolosalna *lista, Kolosalna *el) {
    // Jeśli lista pusta lub nowy element jest największy, to wstawiamy na początek
    if (!lista || porownaj(el->pierwsza_cyfra, lista->pierwsza_cyfra) > 0) {
        el->nastepna = lista;
        return el;
    }
    
    // Szukamy miejsca w środku listy
    Kolosalna *p = lista;
    while (p->nastepna && porownaj(el->pierwsza_cyfra, p->nastepna->pierwsza_cyfra) <= 0) {
        p = p->nastepna;
    }
    // Wstawienie elementu
    el->nastepna = p->nastepna;
    p->nastepna = el;
    return lista;
}

/*
sortuj() sortuje listę składników (potęg 2) malejąco. Jest to część normalizacji
*/
Kolosalna* sortuj(Kolosalna *k) {
    Kolosalna *wynik = NULL;
    while (k) {
        Kolosalna *nast = k->nastepna;
        k->nastepna = NULL;
        wynik = wstaw_posortowane(wynik, k);
        k = nast;
    }
    return wynik;
}

/*
przenies() redukuje, te same elementy - czyli 2^k + 2^k zapisuje jako 2^(k+1)
Jeśli po posortowaniu przenieś znajdzie 2 takie same wykładniki to zapisze je jako jeden wyraz
zgodnie z zasadą 2^k + 2^k = 2^(k+1)
Zmienna bool zmieniono mówi czy doszło do zmiany. Jeśli doszło to trzeba znowu posortować i sprawdzić liczbę/listę.
(Po zmianie nasza liczba może nie być znormalizowana)
*/
Kolosalna* przenies(Kolosalna *k, bool *zmieniono) {
    if (!k || !k->nastepna) return k;
    
    // Sprawdzenie czy obecny i następny wykładnik są równe
    if (porownaj(k->pierwsza_cyfra, k->nastepna->pierwsza_cyfra) == 0) {
        *zmieniono = true;
        Kolosalna *a = k;
        Kolosalna *b = k->nastepna;
        Kolosalna *reszta = b->nastepna;
       
        // Tworzymy liczbę 1 (czyli 2^0, gdzie 0 to NULL)
        Kolosalna *jeden_val = stworz_wezel(); 
        jeden_val->pierwsza_cyfra = NULL; // Reprezentuje 2^0
        
        // Obliczamy nowy wykładnik: stary_wykładnik + 1
        Kolosalna *nowy_wykl = dodaj(a->pierwsza_cyfra, jeden_val);
        usun_kolosalna(jeden_val);
        
        // Tworzymy nowy węzeł z powiększonym wykładnikiem
        Kolosalna *nowy_wezel = stworz_wezel();
        nowy_wezel->pierwsza_cyfra = nowy_wykl;
        nowy_wezel->nastepna = reszta;
        
        // Sprzątanie po starych węzłach
        a->nastepna = NULL;
        b->nastepna = NULL;
        usun_kolosalna(a);
        usun_kolosalna(b);

        return przenies(nowy_wezel, zmieniono);
    }
    // Jeśli nie są równe, idziemy dalej
    k->nastepna = przenies(k->nastepna, zmieniono);
    return k;
}

/*
normalizuj() doprowadza liczbę kolosalną do postaci kanonicznej
(czyli posortowane malejąco i niepowatarzające się wykładniki) - zapewniają nam to poprzednie funkcje
*/
Kolosalna* normalizuj(Kolosalna *k) {
    if (!k) return NULL;
    
    // Najpierw rekurencyjnie normalizujemy same wykładniki
    for (Kolosalna *p = k; p; p = p->nastepna)
        p->pierwsza_cyfra = normalizuj(p->pierwsza_cyfra);
    
    // Pętla sortuj -> redukuj (przenies) -> powtórz jeśli były zmiany
    bool zmieniono;
    do {
        zmieniono = false;
        k = sortuj(k);
        k = przenies(k, &zmieniono);
    } while (zmieniono);
    return k;
}

// funckje, które wykonują działania z zadania (1, 0, +, ., ^, :, *)

/*
dodawanie dwóch liczb kolosalnych - trzeba scalić liczby/listy.
Wynik musi być znormalizowany
*/
Kolosalna* dodaj(Kolosalna *a, Kolosalna *b) {
    if (!a) return kopiuj_kolosalna(b);
    if (!b) return kopiuj_kolosalna(a);

    Kolosalna *wynik = NULL;
    Kolosalna **ogon = &wynik;
    Kolosalna *currA = a, *currB = b;

    // Scalanie list a i b
    while (currA || currB) {
        Kolosalna *nowa = stworz_wezel();
        if (currA && (!currB || porownaj(currA->pierwsza_cyfra, currB->pierwsza_cyfra) >= 0)) {
            nowa->pierwsza_cyfra = kopiuj_kolosalna(currA->pierwsza_cyfra);
            currA = currA->nastepna;
        } else {
            nowa->pierwsza_cyfra = kopiuj_kolosalna(currB->pierwsza_cyfra);
            currB = currB->nastepna;
        }
        *ogon = nowa;
        ogon = &((*ogon)->nastepna);
    }
    //Normalizujemy
    return normalizuj(wynik);
}


/*
Mnożenie liczb kolosalnych.
Korzysta z rozdzielności dodawania względem mnożenia.
2^x * 2*y = 2*(x+y)
*/
Kolosalna* mnoz(Kolosalna *a, Kolosalna *b) {
    if (!a || !b) return NULL; //mnożenie przez 0
    Kolosalna *wynik = NULL;
    
    // Każdy składnik z A mnożymy przez każdy składnik z B
    for (Kolosalna *pa = a; pa; pa = pa->nastepna) {
        for (Kolosalna *pb = b; pb; pb = pb->nastepna) {
            // Dodajemy wykładniki: 2^pa * 2^pb = 2^(pa+pb)
            Kolosalna *wykl = dodaj(pa->pierwsza_cyfra, pb->pierwsza_cyfra);
            
            // Tworzymy jednomian z nowym wykładnikiem
            Kolosalna *jednomian = stworz_wezel();
            jednomian->pierwsza_cyfra = wykl;
            
            // Tworzymy jednomian z nowym wykładnikiem
            Kolosalna *stary = wynik;
            wynik = dodaj(stary, jednomian);
            
            // Sprzątamy niepotrzebne zmienne
            usun_kolosalna(stary);
            usun_kolosalna(jednomian);
        }
    }
    return wynik; // dodaj() robi normalizację, więc tu nie musimy
}

/*
oblicza 2^[liczba kolosalna]
tworzy liczbę kolosalną, której wykładnikiem jest inna liczba Kolosalna
*/
Kolosalna* potega2(Kolosalna *x) {
    Kolosalna *n = stworz_wezel();
    n->pierwsza_cyfra = kopiuj_kolosalna(x);
    return normalizuj(n);
}

// wczytanie i wypisanie liczb kolosalnych

/*
Wczytuje dane z pliku wejściowego
gdy wczyta 1 oznacza to początek liczby wykładnika, a 0 koniec
*/
Kolosalna* wczytaj_kolosalna(void) {
    int c = getchar();
    if (c == '0') return NULL;
    if (c == '1') {
        Kolosalna *lista = NULL, *ostatni = NULL;
        
        // Pętla wczytująca kolejne składniki sumy
        while (c == '1') {
            Kolosalna *nowa = stworz_wezel();
            nowa->pierwsza_cyfra = wczytaj_kolosalna();// Rekurencja dla wykładnika
            
            // Budowanie listy (dodawanie na koniec)
            if (!lista) lista = nowa;
            else ostatni->nastepna = nowa;
            ostatni = nowa;
            c = getchar();
        }
        return lista;
    }
    return NULL;
}

/*
wypisuje liczbę kolosalną zgodnie z gramatyką
*/
void wypisz(Kolosalna *k) {
    if (!k) { putchar('0'); return; }
    for (Kolosalna *p = k; p; p = p->nastepna) {
        putchar('1');
        wypisz(p->pierwsza_cyfra);
    }
    putchar('0');
}

// ostateczny kod
// switch wczytuje w przypadku gdy nie mamy do czynienia z liczbą kolosalną

int main(void) {
    int c;
    while ((c = getchar()) != EOF) {
        if (c == ' ' || c == '\n' || c == '\t' || c == '\r') continue; // ignorujemy te znaki
        
        // Jeśli napotkano '0' lub '1', zaczynamy wczytywać liczbę
        if (c == '0' || c == '1') {
            ungetc(c, stdin); //cofamy znak, żebyśmy mogli go obsłużyć
            push(normalizuj(wczytaj_kolosalna()));
        } else {
            //zajmujemy się operatorami
            switch (c) {
                case '.': {
                    Kolosalna *k = pop();
                    wypisz(k); putchar('\n');
                    usun_kolosalna(k);
                    break;
                }
                case ':': {
                    Kolosalna *k = pop();
                    push(k);
                    push(kopiuj_kolosalna(k));
                    break;
                }
                case '+': {
                    Kolosalna *b = pop(), *a = pop();
                    push(dodaj(a, b));
                    usun_kolosalna(a); usun_kolosalna(b);
                    break;
                }
                case '*': {
                    Kolosalna *b = pop(), *a = pop();
                    push(mnoz(a, b));
                    usun_kolosalna(a); usun_kolosalna(b);
                    break;
                }
                case '^': {
                    Kolosalna *x = pop();
                    push(potega2(x));
                    usun_kolosalna(x);
                    break;
                }
            }
        }
    }
    // Czyszczenie stosu przy zamykaniu programu
    while (Top) usun_kolosalna(pop());
    return 0;
}