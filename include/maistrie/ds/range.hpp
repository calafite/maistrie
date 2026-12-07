#pragma once

#include <iterator>
#include <type_traits>
#include <utility>

namespace maistrie {
namespace ds {
    template <typename Container, typename = void>
    class IsRange : public std::false_type {
    public:
    };

    template <typename Container>
    class IsRange<
        Container,
        std::void_t<
            decltype(std::begin(std::declval<const Container&>())),
            decltype(std::end(std::declval<const Container&>()))>> : public std::true_type {
    public:
    };
} // namespace ds
} // namespace maistrie
