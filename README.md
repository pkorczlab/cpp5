# Skoroszyt

## Wstęp

Studenci powinni poznać:

* poziomy odporności na wyjątki;
* schematy pozwalające zapewnić co najmniej silną odporność na wyjątki;
* zarządzanie pamięcią z użyciem sprytnych wskaźników;
* schemat implementowania semantyki kopiowania przy modyfikowaniu.

---

## Polecenie

W celu ułatwienia sobie nauki do egzaminów grupa studentów informatyki postanowiła usystematyzować swój sposób gromadzenia notatek za pomocą skoroszytu (ang. *binder*). Aby ta metoda była praktyczna i rzeczywiście usystematyzowana, studenci uznali, że skoroszyty muszą spełniać pewne podstawowe wymagania.

Format treści notatek nie powinien być z góry narzucony, jednak musi być spójny w obrębie pojedynczego skoroszytu. Każda notatka powinna być oznaczona unikalną zakładką w obrębie danego skoroszytu, co ułatwia jej wyszukiwanie.

---

## Specyfikacja klasy

Należy zaimplementować szablon klasy `binder` dostępny w przestrzeni nazw `cxx`:

namespace cxx {
template <typename K, typename V> class binder;
}

### Wymagania dla typów

* **Typ klucza `K` (zakładka):**

  * semantyka wartości,
  * konstruktor domyślny,
  * konstruktor kopiujący i przenoszący,
  * operatory przypisania,
  * destruktor,
  * pełny porządek liniowy (wszystkie porównania).

* **Typ wartości `V` (treść notatki):**

  * publiczny konstruktor kopiujący,
  * publiczny destruktor.

---

## Semantyka kopiowania (Copy-On-Write)

Kontener powinien implementować semantykę kopiowania przy modyfikowaniu (*copy-on-write*).

* Kopie współdzielą zasoby.
* Przy modyfikacji tworzona jest kopia danych.
* Optymalizacja stosowana m.in. w Qt i dawnych implementacjach `std::string`.

---

## Operacje

Wszystkie operacje:

* muszą zapewniać **co najmniej silną gwarancję wyjątków**,
* powinny być `noexcept`, jeśli to możliwe,
* mają podaną złożoność przy braku kopiowania.

---

### Konstruktory

binder();
binder(binder const &);
binder(binder &&);

* Złożoność: `O(1)`

---

### Operator przypisania

binder & operator=(binder);

* Argument przez wartość
* Złożoność: `O(1)` + koszt destrukcji

---

### Wstawianie

#### insert_front

void insert_front(K const &k, V const &v);

* Wstawia na początek
* Zakładki muszą być unikalne
* Rzuca `std::invalid_argument` w przypadku duplikatu
* Złożoność: `O(log n)`

#### insert_after

void insert_after(K const &prev_k, K const &k, V const &v);

* Wstawia po `prev_k`
* Rzuca wyjątek jeśli:

  * `k` istnieje
  * `prev_k` nie istnieje
* Złożoność: `O(log n)`

---

### Usuwanie

#### Usunięcie pierwszej notatki

void remove();

* Rzuca wyjątek jeśli pusty
* Złożoność: `O(log n)`

#### Usunięcie po kluczu

void remove(K const &);

* Rzuca wyjątek jeśli brak klucza
* Złożoność: `O(log n)`

---

### Odczyt

V & read(K const &);
V const & read(K const &) const;

* Zwraca referencję
* Wersja nie-const pozwala modyfikować
* Rzuca wyjątek jeśli brak klucza
* Złożoność: `O(log n)`
* Modyfikacje mogą unieważnić referencję

---

### Rozmiar

size_t size() const;

* Złożoność: `O(1)`

---

### Czyszczenie

void clear();

* Usuwa wszystkie elementy
* Złożoność: `O(n)`

---

## Iteratory

Klasa powinna udostępniać:

* `const_iterator`
* `cbegin()`, `cend()`

### Wymagania

* spełnia koncept `std::forward_iterator`
* operacje:

  * przypisanie `=`
  * porównanie `==`, `!=`
  * inkrementacja `++` (prefiksowa i postfiksowa)
  * dereferencja `*`, `->`
* tylko do odczytu (jak `const_iterator`)
* złożoność: `O(1)`
* iterator pozostaje ważny, jeśli nie nastąpiło kopiowanie

---

## Dodatkowe wymagania

* brak dodatkowych metod poza specyfikacją
* stosować `const` i `noexcept`, gdzie uzasadnione
* przechowywać tylko jedną kopię danych
* klasa musi być przezroczysta na wyjątki
* niepowodzenia operacji:

  * nie zmieniają stanu obiektu
  * nie unieważniają iteratorów

---

## Kompilacja

g++ -Wall -Wextra -O2 -std=c++20 *.cpp

---

## Wymagania dotyczące rozwiązania

* plik: `binder.h`
* oddanie przez Moodle

---

## Ocenianie

### Testy automatyczne

* 1 punkt za każdą z 6 grup testów
* sprawdzanie pamięci:

valgrind --error-exitcode=123 --leak-check=full --show-leak-kinds=all --errors-for-leak-kinds=all --run-cxx-freeres=yes -q

* -1 punkt za:

  * złą nazwę pliku
  * ostrzeżenia kompilatora

---

### Jakość kodu (0–4 pkt)

Odejmowane punkty za:

* słabe formatowanie
* złą złożoność
* nieczytelny kod
* błędne lub brak `noexcept`
* zaśmiecanie przestrzeni nazw
* zbędne `#include`
* ignorowanie wcześniejszych uwag

---

### Dodatkowe błędy

* brak header guard
* brak `const`
* nieefektywne COW
* nadmiarowe kopiowanie
* użycie `new` zamiast `std::make_shared`
