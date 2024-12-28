#ifndef BINDER_H
#define BINDER_H

#include <map>
#include <list>
#include <memory>
#include <stdexcept>


// TODO: co jeśli insertuję klucz, który już jest na mapie? 

namespace cxx {
	/*
	Założenia o K i V:
    Typ klucza (zakładki) K ma semantykę wartości, czyli dostępne są dla niego:
		- bezparametrowy konstruktor domyślny
        - konstruktor kopiujący
        - konstruktor przenoszący
        - operatory przypisania
        - destruktor. 
    Na typie K zdefiniowany jest porządek liniowy 
    i można na obiektach tego typu wykonywać wszelkie porównania. 
      
    O typie V (treści notatki) można jedynie założyć, 
    że ma publiczny konstruktor kopiujący i publiczny destruktor.
    */
    template <typename K, typename V> 
    class binder {
    public:
        /*
        Konstruktory: 
        	- bezparametrowy tworzący pusty skoroszyt
            - kopiujący i przenoszący. 
        Złożoność O(1)
        */
        binder() {
			notes = std::make_shared<list>();
			note_finder = std::make_shared<finder>();
            edition = false;
		}
        binder(binder const &that) {
            notes = that.notes;
            note_finder = that.note_finder;
            edition = false;
            if (that.edition)
                make_copy();
        }
        binder(binder &&that) {
            std::swap(notes, that.notes); // TODO: to chyba powinno być inaczej, pls Korczu ogarnij
            std::swap(note_finder, that.note_finder);
            edition = false;
        }

        /*
        Operator przypisania, który przyjmuje argument przez wartość. 
        Złożoność O(1) plus czas niszczenia nadpisywanego obiektu.
        */
        binder &operator=(binder that) {
            auto new_notes = that.notes;
            auto new_note_finder = that.note_finder;

			std::swap(notes, new_notes);
			std::swap(note_finder, new_note_finder);

            if (that.edition)
                make_copy();
            edition = false;
		}
        /*
        Metoda insert_front wstawia na początek skoroszytu notatkę z podaną zakładką. 
        Aby zachować unikalność zakładek, nie można wstawić nowej notatki 
        z zakładką używaną aktualnie w skoroszycie – 
        w takiej sytuacji metoda podnosi wyjątek std::invalid_argument. 
        Złożoność O(logn).
        */
        void insert_front(K const &k, V const &v) {
			if (note_finder->contains(k))
				throw std::invalid_argument("Binder already has a note with key k.");

			check_copy();

            try {
                notes->push_front({nullptr, v});
            }
            catch (...) {
                throw;
            }
            try {
                auto [map_it, _] = note_finder->insert({k, notes->begin()});
                notes->begin()->first = &(map_it->first); // TODO: zmien na shared_ptr
            }
            catch (...) {
                notes->pop_front();
                throw;
            }    
            edition = false;
		}
        /*
        Metoda insert_after pozwala umieścić notatkę z podaną zakładką k bezpośrednio 
        za notatką z zakładką prev_k. Metoda działa podobnie jak insert_front, 
        jednak podnosi wyjątek std::invalid_argument również w sytuacji, 
        gdy zakładki prev_k nie można znaleźć w skoroszycie. Złożoność O(logn).
        */
        void insert_after(K const &prev_k, K const &k, V const &v) {
			if (!note_finder->contains(prev_k))
				throw std::invalid_argument("Binder doesn't have a note with key prev_k.");

			if ((*note_finder).contains(k))
				throw std::invalid_argument("Binder already has a note with key k.");

			check_copy();
            
            auto it_prev = (*note_finder)[prev_k];
            auto new_note = notes->begin();
            try {    
                new_note = notes->insert(++it_prev, {nullptr, v});
            }
            catch (...) {
                throw;
            }
            try {
                auto [map_it, _] = note_finder->insert({k, new_note});
                new_note->first = &(map_it->first); // TODO: zmien na shared_ptr
            }
            catch (...) {
                notes->erase(new_note);
                throw;
            }
            edition = false;
		}
        /*
        Bezparametrowa metoda remove usuwa pierwszą notatkę ze skoroszytu. 
        Jeśli skoroszyt jest pusty, to podnosi wyjątek std::invalid_argument. Złożoność O(logn).
        */
        void remove() {
			if(notes->empty())
				throw std::invalid_argument("Binder is empty!");

			check_copy();
            
            auto note = notes->begin();    
            note_finder->erase(*(note->first));
            notes->pop_front();
            edition = false;
		}
        /*
        Jednoparametrowa metoda remove usuwa ze skoroszytu notatkę z podaną zakładką. 
        Jeśli takiej notatki nie ma w skoroszycie, to podnosi wyjątek std::invalid_argument. 
        Złożoność O(logn).
        */
        void remove(K const &k) {
			if (!note_finder->contains(k))
				throw std::invalid_argument("Binder doesn't have a note with key k.");

			check_copy();
            
            auto note = (*note_finder)[k];
            note_finder->erase(k);
            notes->erase(note);
            edition = false;
		}
        /*
        Jednoparametrowe metody read zwracają referencję do notatki, oznaczonej podaną zakładką.
        W wersji nie-const zwrócona referencja powinna umożliwiać modyfikowanie notatki. 
        Operacja modyfikująca skoroszyt może unieważnić zwróconą referencję. 
        Jeśli notatki z podaną zakładką nie ma w skoroszycie, metoda podnosi wyjątek std::invalid_argument. 
        Złożoność O(logn).
        */
        V & read(K const &k) {
			if (!note_finder->contains(k))
				throw std::invalid_argument("Binder doesn't have a note with key k.");

			check_copy(); 
            edition = true;

			return (*note_finder)[k]->second; 
		}
        V const & read(K const &k) const {
			if (!note_finder->contains(k))
				throw std::invalid_argument("Binder doesn't have a note with key k.");

			return (*note_finder)[k]->second; 
		}
        /*
        Metoda size zwraca liczbę notatek w skoroszycie. Złożoność O(1).
        */
        size_t size() const {
			return notes->size();
		}
        /*
    	Metoda clear opróżnia skoroszyt (przygotowując go na następny semestr), 
        czyli usuwa z niego wszystkie notatki. Złożoność O(n).
        */
        void clear() {
			check_copy();
            
            auto new_notes = std::make_shared<list>();
            auto new_note_finder = std::make_shared<finder>();
            
            edition = false;
			std::swap(notes, new_notes);
			std::swap(note_finder, note_finder);
		}

        /*
        Dodatkowo, aby umożliwić szybkie przeczytanie wszystkich notatek (na przykład w ramach powtarzania przed egzaminem), 
        skoroszyt powinien umożliwić efektywne przekartkowanie go, to znaczy udostępnić Iterator const_iterator 
        i metody cbegin, cend, oraz działające na iteratorze:
            	- operatory przypisania (=)
            	- porównania (== i !=)
            	- inkrementacji (zarówno prefiksowy, jak i postfiksowy operator ++)
                - dostępu do wartości (* i ->) pozwalające przeglądać notatki w kolejności ich występowania w skoroszycie. 
            
        Jeśli nie nastąpiło skopiowanie skoroszytu, iterator pozostaje ważny. 
            
        Iterator musi spełniać koncept std::forward_iterator. Wszelkie operacje w czasie O(1). 
            
        Iterator służy jedynie do przeglądania notatek i za jego pomocą nie można modyfikować skoroszytu, 
        więc zachowuje się jak const_iterator z biblioteki standardowej.

        Kończąc uzgadnianie spójnego formatu skoroszytów, 
        studenci uznali, że nie musi on udostępniać innych metod niż wyżej wymienione 
        (jak na przykład wyszukiwanie zakładek niepodnoszące wyjątków – 
        najwyżej kolega bez wiedzy o nich będzie miał utrudniony dostęp 
        do szybkiego przeszukiwania tworzonego w trudzie skoroszytu). 
        Waszym zadaniem jest pomóc tej grupie studentów poprzez stworzenie 
        implementacji skoroszytów spełniającej wszystkie wymienione cechy.
        */

        using list_it = typename std::list<std::pair<const K *, V>>::const_iterator;
        class const_iterator { // TODO: ustaw odpowiednio edition jeśli to potrzebne!
        public:
            const_iterator(list_it that_it) noexcept : it(that_it) {}

            const V &operator*() const noexcept { return it->second; } 
            const V *operator->() const noexcept { return &(it->second); }

            const_iterator &operator++() noexcept {
                ++it;
                return *this;
            }

            const_iterator operator++(int) noexcept {
                const_iterator temp = *this;
                ++it;
                return temp;
            }

            bool operator==(const const_iterator &that) const noexcept { return it == that.it; }
            bool operator!=(const const_iterator &that) const noexcept { return it != that.it; }

        private:
            list_it it;
        };

        const_iterator cbegin() const noexcept {
            return const_iterator(notes->cbegin());
        }

        const_iterator cend() const noexcept {
            return const_iterator(notes->cend());
        }

       	/*
        Tam gdzie jest to możliwe i uzasadnione, należy opatrzyć metody kwalifikatorami const i noexcept.

        Obiekt klasy binder powinien przechowywać tylko po jednej kopii wstawionych zakładek i notatek.

        Klasa binder powinna być przezroczysta na wyjątki, czyli powinna przepuszczać wszelkie wyjątki 
        zgłaszane przez wywoływane przez nią funkcje i przez operacje na jej składowych, 
        a obserwowalny stan obiektu nie powinien się zmieniać. 
        W szczególności operacje modyfikujące zakończone niepowodzeniem nie mogą unieważniać iteratorów.

       */
    private:
        using list = std::list<std::pair<const K *, V>>;
		using finder = std::map<K, typename list::iterator>; 
		using shared_list = std::shared_ptr<list>; 
		using shared_finder = std::shared_ptr<finder>; // TODO: każdy klucz jest trzymany w 2 miejscach!!! zmień to!

		shared_list notes;
		shared_finder note_finder;
        bool edition = false;

		void check_copy() {
			if(notes.unique())
				return;
			make_copy();
		}

        void make_copy() {
            auto new_notes = std::make_shared<list>(*notes);
			auto new_note_finder = std::make_shared<finder>(*note_finder);

            for (auto note = new_notes->begin(); note != new_notes->end(); ++note)
                (*new_note_finder)[*note->first] = note;
            
            std::swap(notes, new_notes);
            std::swap(note_finder, new_note_finder);
        }
    };
}

#endif // BINDER_H
