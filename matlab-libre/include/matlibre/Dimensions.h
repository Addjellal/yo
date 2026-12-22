// Dimensions.h — les dimensions d'une valeur, sans allocation.
//
// Toute valeur porte ses dimensions, et presque toutes en ont deux : un
// std::vector<int> demandait au système huit octets pour les ranger, à
// chaque scalaire qu'une boucle calcule. Dims garde quatre dimensions sur
// place et ne prend de mémoire qu'au-delà.
//
// Dims a l'interface de std::vector<int> dont le reste du code se sert, et
// passe de l'un à l'autre.
#pragma once

#include <algorithm>
#include <cstddef>
#include <initializer_list>
#include <iterator>
#include <type_traits>
#include <vector>

namespace matlibre {

class Dims {
public:
    using value_type = int;
    using size_type = std::size_t;
    using difference_type = std::ptrdiff_t;
    using reference = int&;
    using const_reference = const int&;
    using iterator = int*;
    using const_iterator = const int*;
    using reverse_iterator = std::reverse_iterator<iterator>;
    using const_reverse_iterator = std::reverse_iterator<const_iterator>;

    Dims() noexcept {}
    Dims(std::initializer_list<int> l) { copier(l.begin(), l.size()); }
    explicit Dims(size_type n, int v = 0) { resize(n, v); }
    Dims(const std::vector<int>& v) { copier(v.data(), v.size()); }  // NOLINT : voulu
    template <class It, class = typename std::iterator_traits<It>::iterator_category>
    Dims(It a, It b) { assign(a, b); }
    Dims(const Dims& o) { copier(o.data(), o.n_); }
    Dims(Dims&& o) noexcept { prendre(o); }
    Dims& operator=(const Dims& o) {
        if (this != &o) copier(o.data(), o.n_);
        return *this;
    }
    Dims& operator=(Dims&& o) noexcept {
        if (this != &o) {
            if (loin()) delete[] range_.loin;
            prendre(o);
        }
        return *this;
    }
    Dims& operator=(std::initializer_list<int> l) {
        copier(l.begin(), l.size());
        return *this;
    }
    ~Dims() {
        if (loin()) delete[] range_.loin;
    }
    operator std::vector<int>() const { return {begin(), end()}; }  // NOLINT : voulu

    size_type size() const { return n_; }
    bool empty() const { return n_ == 0; }
    size_type capacity() const { return place_; }
    int* data() { return loin() ? range_.loin : range_.ici; }
    const int* data() const { return loin() ? range_.loin : range_.ici; }
    int& operator[](size_type k) { return data()[k]; }
    const int& operator[](size_type k) const { return data()[k]; }
    int& front() { return data()[0]; }
    const int& front() const { return data()[0]; }
    int& back() { return data()[n_ - 1]; }
    const int& back() const { return data()[n_ - 1]; }
    iterator begin() { return data(); }
    iterator end() { return data() + n_; }
    const_iterator begin() const { return data(); }
    const_iterator end() const { return data() + n_; }
    const_iterator cbegin() const { return begin(); }
    const_iterator cend() const { return end(); }
    reverse_iterator rbegin() { return reverse_iterator(end()); }
    reverse_iterator rend() { return reverse_iterator(begin()); }
    const_reverse_iterator rbegin() const { return const_reverse_iterator(end()); }
    const_reverse_iterator rend() const { return const_reverse_iterator(begin()); }

    void clear() { n_ = 0; }
    void reserve(size_type n) {
        if (n <= place_) return;
        int* neuf = new int[n];
        std::copy(begin(), end(), neuf);
        if (loin()) delete[] range_.loin;
        range_.loin = neuf;
        place_ = (unsigned)n;
    }
    void resize(size_type n, int v = 0) {
        if (n > place_) reserve(std::max<size_type>(n, 2 * (size_type)place_));
        if (n > n_) std::fill(data() + n_, data() + n, v);
        n_ = (unsigned)n;
    }
    void push_back(int v) { resize((size_type)n_ + 1, v); }
    template <class... A>
    int& emplace_back(A&&... a) {
        push_back(int(std::forward<A>(a)...));
        return back();
    }
    void pop_back() { --n_; }
    void assign(size_type n, int v) {
        n_ = 0;
        resize(n, v);
    }
    // La suite peut venir de ces dimensions mêmes : elle se lit d'abord.
    template <class It, class = typename std::iterator_traits<It>::iterator_category>
    void assign(It a, It b) {
        Dims neuves;
        for (; a != b; ++a) neuves.push_back((int)*a);
        *this = std::move(neuves);
    }
    void assign(std::initializer_list<int> l) { copier(l.begin(), l.size()); }
    iterator insert(const_iterator ou, int v) { return insert(ou, (size_type)1, v); }
    iterator insert(const_iterator ou, size_type n, int v) {
        const size_type rang = (size_type)(ou - begin());
        const size_type avant = n_;
        resize(avant + n);
        std::copy_backward(begin() + rang, begin() + avant, end());
        std::fill(begin() + rang, begin() + rang + n, v);
        return begin() + rang;
    }
    template <class It, class = typename std::iterator_traits<It>::iterator_category>
    iterator insert(const_iterator ou, It a, It b) {
        const size_type rang = (size_type)(ou - begin());
        const Dims ajout(a, b);
        insert(ou, ajout.size(), 0);
        std::copy(ajout.begin(), ajout.end(), begin() + rang);
        return begin() + rang;
    }
    iterator erase(const_iterator a, const_iterator b) {
        const size_type rang = (size_type)(a - begin());
        std::copy(b, cend(), begin() + rang);
        n_ -= (unsigned)(b - a);
        return begin() + rang;
    }
    iterator erase(const_iterator a) { return erase(a, a + 1); }
    void swap(Dims& o) noexcept { std::swap(*this, o); }

    friend bool operator==(const Dims& a, const Dims& b) {
        return a.n_ == b.n_ && std::equal(a.begin(), a.end(), b.begin());
    }
    friend bool operator!=(const Dims& a, const Dims& b) { return !(a == b); }
    friend bool operator<(const Dims& a, const Dims& b) {
        return std::lexicographical_compare(a.begin(), a.end(), b.begin(), b.end());
    }

private:
    static constexpr unsigned kIci = 4;
    bool loin() const { return place_ > kIci; }
    void copier(const int* source, size_type n) {
        if (n > place_) {
            // SOURCE n'est pas chez nous : elle ne tiendrait pas dans la place
            n_ = 0;
            reserve(n);
        }
        std::copy(source, source + n, data());
        n_ = (unsigned)n;
    }
    void prendre(Dims& o) noexcept {
        range_ = o.range_;
        n_ = o.n_;
        place_ = o.place_;
        o.n_ = 0;
        o.place_ = kIci;
    }

    unsigned n_ = 0;
    unsigned place_ = kIci;
    union {
        int ici[kIci];
        int* loin;
    } range_ = {{0, 0, 0, 0}};
};

inline void swap(Dims& a, Dims& b) noexcept { a.swap(b); }

}  // namespace matlibre
