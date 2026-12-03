
#include <cmath>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>
#include <windows.h>   // polskie znaki w konsoli 

#include <nlohmann/json.hpp> //parsowanie json

using namespace std;
using json = nlohmann::json;

struct Wezel {
    double lat;
    double lon;
};

struct Punkt {
    string nazwa;
    double lat;
    double lon;
    string wysokosc;   // na razie jako sam tekst prosto z pliku
    int wierzcholek;   // jesli najblizszy wezel szlaku to -1 to jest za daleko 
    double odl_od_szlaku;
};

struct Krawedz {
    int dokad;
    double dlugosc;
    string kolor;
};

// na razie zmienne globalne, do uporzadkowania
vector<Wezel> wezly;
vector<Punkt> punkty;
vector<vector<Krawedz> > graf;   // graf[i] = krawedzie z wezla wezly[i]

const double PI = 3.14159265358979;

// wzor haversine oodleglosc w metrach
double odleglosc(double lat1, double lon1, double lat2, double lon2) {
    double R = 6371000;
    double dlat = (lat2 - lat1) * PI / 180;
    double dlon = (lon2 - lon1) * PI / 180;
    double a = sin(dlat / 2) * sin(dlat / 2) +
               cos(lat1 * PI / 180) * cos(lat2 * PI / 180) * sin(dlon / 2) * sin(dlon / 2);
    return 2 * R * atan2(sqrt(a), sqrt(1 - a));
}

//drogi nie maja numerow wezlow, ale jesli dwie sie lacza to maja punkt o tych samych wspolrzednych, wiec powstaje wezel grafu.
//poki co to wyszukiwanie jest liniowe, zajmuje duzo czasu, 2do:PRZYSPIESZYC TO - sortowanie??
int wezelDlaWspolrzednych(double lat, double lon) {
    for (int i = 0; i < (int)wezly.size(); i++) {
        if (wezly[i].lat == lat && wezly[i].lon == lon) return i;
    }
    Wezel w = {lat, lon};
    wezly.push_back(w);
    graf.push_back(vector<Krawedz>());
    return wezly.size() - 1;
}

string kolorDrogi(json wlasciwosci) {
    if (!wlasciwosci.contains("@relations")) return "";
    json relacje = wlasciwosci["@relations"];
    for (int i = 0; i < (int)relacje.size(); i++) {
        json tagi = relacje[i]["reltags"];
        if (tagi.value("route", "") == "hiking" && tagi.value("colour", "") != "") {
            return tagi["colour"];  
        }
    }
    return "";
}

bool wczytaj(string nazwa_pliku) {
    ifstream plik(nazwa_pliku);
    if (!plik) {
        cout << "nie mozna otworzyc pliku " << nazwa_pliku << endl;
        return false;
    }
    json dane = json::parse(plik);
    if (!dane.contains("features")) {
        cout << "to nie jest plik geojson (brak \"features\")" << endl;
        return false;
    }
    json obiekty = dane["features"];

    for (int i = 0; i < (int)obiekty.size(); i++) {
        json geometria = obiekty[i]["geometry"];
        json wlasciwosci = obiekty[i]["properties"];
        if (geometria.is_null()) continue;
        string typ = geometria["type"];

        // szczyt/przelecz
        if (typ == "Point") {
            string natural = wlasciwosci.value("natural", "");
            if ((natural == "peak" || natural == "saddle") && wlasciwosci.contains("name")) {
                Punkt p;
                p.nazwa = wlasciwosci["name"];
                p.lon = geometria["coordinates"][0];   // w geojson najpierw dlugosc potem szerokosc
                p.lat = geometria["coordinates"][1];
                p.wysokosc = wlasciwosci.value("ele", "?");
                p.wierzcholek = -1;
                p.odl_od_szlaku = 0;
                punkty.push_back(p);
            }
        }

        // droga - jesli nalezy do szlaku laczy kolejne punkty krawedziami
        if (typ == "LineString") {
            string kolor = kolorDrogi(wlasciwosci);
            if (kolor == "") continue;
            json wsp = geometria["coordinates"];
            int poprzedni = -1;
            for (int k = 0; k < (int)wsp.size(); k++) {
                int v = wezelDlaWspolrzednych(wsp[k][1], wsp[k][0]);
                if (poprzedni != -1) {
                    double d = odleglosc(wezly[poprzedni].lat, wezly[poprzedni].lon, wezly[v].lat, wezly[v].lon);
                    Krawedz k1 = {v, d, kolor};
                    Krawedz k2 = {poprzedni, d, kolor};
                    graf[poprzedni].push_back(k1);
                    graf[v].push_back(k2);
                }
                poprzedni = v;
            }
        }
    }

    // kazdy szczyt laczy z najblizszym wezlem szlaku (do 500 m)
    for (int i = 0; i < (int)punkty.size(); i++) {
        double najmniej = 1e18;
        for (int w = 0; w < (int)wezly.size(); w++) {
            double d = odleglosc(punkty[i].lat, punkty[i].lon, wezly[w].lat, wezly[w].lon);
            if (d < najmniej) {
                najmniej = d;
                punkty[i].wierzcholek = w;
            }
        }
        punkty[i].odl_od_szlaku = najmniej;
        if (najmniej > 500) punkty[i].wierzcholek = -1;
    }
    return true;
}

int znajdzPunkt(string nazwa) {
    for (int i = 0; i < (int)punkty.size(); i++) {
        if (punkty[i].nazwa == nazwa) return i;   
    }
    return -1;
}

// dijkstra z tablica bez kolejki priorytetowej O(V^2)
void trasa(int skad, int dokad) {
    int start = punkty[skad].wierzcholek;
    int cel = punkty[dokad].wierzcholek;
    if (start == -1 || cel == -1) {
        cout << "punkt jest za daleko od szlaku" << endl;
        return;
    }

    int n = wezly.size();
    vector<double> odl(n, 1e18);
    vector<int> poprzedni(n, -1);
    vector<string> kolor_do(n, "");   // kolorem jakiego szlaku doszlismy do wezla
    vector<bool> gotowy(n, false);
    odl[start] = 0;

    for (int krok = 0; krok < n; krok++) {
        // najblizszy jeszcze niegotowy wezel
        int u = -1;
        for (int i = 0; i < n; i++) {
            if (!gotowy[i] && (u == -1 || odl[i] < odl[u])) u = i;
        }
        if (u == -1 || odl[u] == 1e18) break;
        gotowy[u] = true;
        if (u == cel) break;

        for (int j = 0; j < (int)graf[u].size(); j++) {
            Krawedz e = graf[u][j];
            if (odl[u] + e.dlugosc < odl[e.dokad]) {
                odl[e.dokad] = odl[u] + e.dlugosc;
                poprzedni[e.dokad] = u;
                kolor_do[e.dokad] = e.kolor;
            }
        }
    }

    if (odl[cel] == 1e18) {
        cout << "nie ma takiej trasy:(" << endl;
        return;
    }

    // odtwarza trase od konca i odwraca
    vector<int> sciezka;
    for (int v = cel; v != -1; v = poprzedni[v]) sciezka.push_back(v);
    vector<int> od_poczatku;
    for (int i = sciezka.size() - 1; i >= 0; i--) od_poczatku.push_back(sciezka[i]);

    double razem = odl[cel] + punkty[skad].odl_od_szlaku + punkty[dokad].odl_od_szlaku;
    cout << endl << "trasa: " << punkty[skad].nazwa << " -> " << punkty[dokad].nazwa << endl;
    cout << "dojscie do szlaku: " << (int)punkty[skad].odl_od_szlaku << " m" << endl;

    // laczy kolejne krawedzie tego samego koloru w jeden odcinek
    string kolor = "";
    double dlugosc = 0;
    for (int i = 1; i < (int)od_poczatku.size(); i++) {
        int v = od_poczatku[i];
        double d = odl[v] - odl[od_poczatku[i - 1]];
        if (kolor_do[v] != kolor && kolor != "") {
            cout << "szlak " << kolor << ": " << (int)dlugosc << " m" << endl;
            dlugosc = 0;
        }
        kolor = kolor_do[v];
        dlugosc += d;
    }
    if (kolor != "") cout << "szlak " << kolor << ": " << (int)dlugosc << " m" << endl;

    cout << "zejscie do celu: " << (int)punkty[dokad].odl_od_szlaku << " m" << endl;
    cout << "razem: " << (int)razem << " m, ok. " << (int)(razem / 4000 * 60) << " min" << endl;
}

void listaPunktow() {
    cout << endl;
    for (int i = 0; i < (int)punkty.size(); i++) {
        cout << i + 1 << ". " << punkty[i].nazwa << " (" << punkty[i].wysokosc << " m)";
        if (punkty[i].wierzcholek == -1) cout << " - za daleko od szlaku";
        cout << endl;
    }
}

int main(int argc, char* argv[]) {
    SetConsoleOutputCP(CP_UTF8);

    if (argc == 4) {
        if (!wczytaj(argv[1])) return 1;
        int a = znajdzPunkt(argv[2]);
        int b = znajdzPunkt(argv[3]);
        if (a == -1 || b == -1) {
            cout << "nie ma takiego punktu" << endl;
            return 1;
        }
        trasa(a, b);
        return 0;
    }

    string plik = "data/przyklad.geojson";
    cout << "wczytywanie " << plik << "..." << endl;
    bool ok = false;
    try {
        ok = wczytaj(plik);
    } catch (exception& e) {
        cout << "blad wczytywania: " << e.what() << endl;
    }
    if (!ok) {
        system("pause");   // zeby okno nie zamknelo sie od razu
        return 1;
    }
    cout << "wczytano " << punkty.size() << " punktow, " << wezly.size() << " wezlow" << endl;

    while (true) {
        cout << endl << "1 - lista punktow, 2 - trasa, 0 - koniec: ";
        int wybor;
        if (!(cin >> wybor)) {   // wpisano cos innego niz liczbe
            if (cin.eof()) break;
            cin.clear();
            cin.ignore(10000, '\n');
            continue;
        }
        if (wybor == 0) break;
        if (wybor == 1) listaPunktow();
        if (wybor == 2) {
            // na razie po numerze z listy
            int a, b;
            cout << "skad (numer): ";
            cin >> a;
            cout << "dokad (numer): ";
            cin >> b;
            if (a < 1 || a > (int)punkty.size() || b < 1 || b > (int)punkty.size()) cout << "zly numer" << endl;
            else trasa(a - 1, b - 1);
        }
    }
    return 0;
}
