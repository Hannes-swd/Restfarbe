#pragma once
#include <string>
// Das Spiel ist auf Deutsch geschrieben. Andere Sprachen werden erst beim Anzeigen eingesetzt,
// deshalb sind Spielstaende in jeder Sprache gleich. Die Woerter stehen in data/sprache/englisch.txt:
//   D deutscher Text      {} steht fuer beliebige Woerter, {n} fuer eine Zahl
//   E englischer Text     {} der Reihe nach, oder {1} {2} wenn die Reihenfolge anders ist
enum class Sprache : int { Deutsch, Englisch };
void spracheSetzen(Sprache s);
Sprache sprache();
Sprache spracheVomSystem();                     // Deutsch, wenn Windows deutsch ist, sonst Englisch
std::string tr(const std::string& deutsch);     // fuer alles, was angezeigt wird (nur im Hauptthread)
bool uebersetzt(const std::string& deutsch);   // steht genau dieser Text im englischen Wörterbuch? (für Tests)
void trFertig(const std::string& text);          // schon übersetzt, zum Beispiel eine umbrochene Zeile: nicht noch einmal nachschlagen
std::string trFest(const std::string& deutsch); // nur ganze Texte, ohne Zwischenspeicher: Schilder, auch in Threads
