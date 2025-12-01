#ifndef COMBINATORS_H
#define COMBINATORS_H

#include "Parser.h"
#include <tuple>
#include <vector>
#include <functional>

using Parser::string_view;
using Parser::Optional;
using Parser::nullopt;

namespace Parser {

// seq combinator for two parsers
template <typename T1, typename T2>
struct SeqResult {
    T1 first;
    T2 second;

    SeqResult(T1&& f, T2&& s) : first(std::move(f)), second(std::move(s)) {}
};

template <typename T1, typename T2>
Result<SeqResult<T1, T2>> seq_impl(const Parser<T1>& p1, const Parser<T2>& p2, Input input) {
    auto res1 = p1(input);
    if (!res1) {
        return Result<SeqResult<T1, T2>>(nullopt, input, 0);
    }

    auto res2 = p2(res1.remaining);
    if (!res2) {
        return Result<SeqResult<T1, T2>>(nullopt, input, 0);
    }

    return Result<SeqResult<T1, T2>>(
        SeqResult<T1, T2>(std::move(*res1.value), std::move(*res2.value)),
        res2.remaining,
        res1.consumed + res2.consumed
    );
}

template <typename T1, typename T2>
Parser<SeqResult<T1, T2>> seq(const Parser<T1>& p1, const Parser<T2>& p2) {
    return Parser<SeqResult<T1, T2>>([p1, p2](Input input) {
        return seq_impl(p1, p2, input);
    });
}

// alt combinator for two parsers
template <typename T>
Result<T> alt_impl(const Parser<T>& p1, const Parser<T>& p2, Input input) {
    auto res1 = p1(input);
    if (res1) {
        return res1;
    }
    return p2(input);
}

template <typename T>
Parser<T> alt(const Parser<T>& p1, const Parser<T>& p2) {
    return Parser<T>([p1, p2](Input input) {
        return alt_impl(p1, p2, input);
    });
}

// many0 combinator (zero or more times)
template <typename T>
Result<std::vector<T>> many0_impl(const Parser<T>& p, Input input) {
    std::vector<T> results;
    Position total_consumed = 0;
    Input current = input;

    while (true) {
        auto res = p(current);
        if (!res) {
            break;
        }
        results.push_back(std::move(*res.value));
        total_consumed += res.consumed;
        current = res.remaining;
    }

    return Result<std::vector<T>>(std::move(results), current, total_consumed);
}

template <typename T>
Parser<std::vector<T>> many0(const Parser<T>& p) {
    return Parser<std::vector<T>>([p](Input input) {
        return many0_impl(p, input);
    });
}

// many1 combinator (one or more times)
template <typename T>
Result<std::vector<T>> many1_impl(const Parser<T>& p, Input input) {
    auto first_res = p(input);
    if (!first_res) {
        return Result<std::vector<T>>(nullopt, input, 0);
    }

    std::vector<T> results;
    results.push_back(std::move(*first_res.value));
    Position total_consumed = first_res.consumed;
    Input current = first_res.remaining;

    while (true) {
        auto res = p(current);
        if (!res) {
            break;
        }
        results.push_back(std::move(*res.value));
        total_consumed += res.consumed;
        current = res.remaining;
    }

    return Result<std::vector<T>>(std::move(results), current, total_consumed);
}

template <typename T>
Parser<std::vector<T>> many1(const Parser<T>& p) {
    return Parser<std::vector<T>>([p](Input input) {
        return many1_impl(p, input);
    });
}

// separated_list combinator
template <typename T, typename S>
Result<std::vector<T>> separated_list_impl(const Parser<T>& p, const Parser<S>& sep, Input input) {
    auto first_res = p(input);
    if (!first_res) {
        return Result<std::vector<T>>(std::vector<T>(), input, 0);
    }

    std::vector<T> results;
    results.push_back(std::move(*first_res.value));
    Position total_consumed = first_res.consumed;
    Input current = first_res.remaining;

    while (true) {
        auto sep_res = sep(current);
        if (!sep_res) {
            break;
        }

        auto val_res = p(sep_res.remaining);
        if (!val_res) {
            break;
        }

        results.push_back(std::move(*val_res.value));
        total_consumed += sep_res.consumed + val_res.consumed;
        current = val_res.remaining;
    }

    return Result<std::vector<T>>(std::move(results), current, total_consumed);
}

template <typename T, typename S>
Parser<std::vector<T>> separated_list(const Parser<T>& p, const Parser<S>& sep) {
    return Parser<std::vector<T>>([p, sep](Input input) {
        return separated_list_impl(p, sep, input);
    });
}

// delimited combinator
template <typename L, typename T, typename R>
Result<T> delimited_impl(const Parser<L>& left, const Parser<T>& p, const Parser<R>& right, Input input) {
    auto left_res = left(input);
    if (!left_res) {
        return Result<T>(nullopt, input, 0);
    }

    auto val_res = p(left_res.remaining);
    if (!val_res) {
        return Result<T>(nullopt, input, 0);
    }

    auto right_res = right(val_res.remaining);
    if (!right_res) {
        return Result<T>(nullopt, input, 0);
    }

    return Result<T>(std::move(*val_res.value), right_res.remaining, left_res.consumed + val_res.consumed + right_res.consumed);
}

template <typename L, typename T, typename R>
Parser<T> delimited(const Parser<L>& left, const Parser<T>& p, const Parser<R>& right) {
    return Parser<T>([left, p, right](Input input) {
        return delimited_impl(left, p, right, input);
    });
}

// preceded combinator
template <typename P, typename T>
Result<T> preceded_impl(const Parser<P>& pre, const Parser<T>& p, Input input) {
    auto pre_res = pre(input);
    if (!pre_res) {
        return Result<T>(nullopt, input, 0);
    }

    auto val_res = p(pre_res.remaining);
    if (!val_res) {
        return Result<T>(nullopt, input, 0);
    }

    return Result<T>(std::move(*val_res.value), val_res.remaining, pre_res.consumed + val_res.consumed);
}

template <typename P, typename T>
Parser<T> preceded(const Parser<P>& pre, const Parser<T>& p) {
    return Parser<T>([pre, p](Input input) {
        return preceded_impl(pre, p, input);
    });
}

// terminated combinator
template <typename T, typename S>
Result<T> terminated_impl(const Parser<T>& p, const Parser<S>& suf, Input input) {
    auto val_res = p(input);
    if (!val_res) {
        return Result<T>(nullopt, input, 0);
    }

    auto suf_res = suf(val_res.remaining);
    if (!suf_res) {
        return Result<T>(nullopt, input, 0);
    }

    return Result<T>(std::move(*val_res.value), suf_res.remaining, val_res.consumed + suf_res.consumed);
}

template <typename T, typename S>
Parser<T> terminated(const Parser<T>& p, const Parser<S>& suf) {
    return Parser<T>([p, suf](Input input) {
        return terminated_impl(p, suf, input);
    });
}

// map combinator
template <typename T, typename U, typename F>
Result<U> map_impl(const Parser<T>& p, F&& f, Input input) {
    auto res = p(input);
    if (!res) {
        return Result<U>(nullopt, input, 0);
    }
    return Result<U>(f(std::move(*res.value)), res.remaining, res.consumed);
}

template <typename T, typename U, typename F>
Parser<U> map(const Parser<T>& p, F&& f) {
    return Parser<U>([p, f = std::forward<F>(f)](Input input) {
        return map_impl(p, f, input);
    });
}

// flat_map combinator
template <typename T, typename U, typename F>
Result<U> flat_map_impl(const Parser<T>& p, F&& f, Input input) {
    auto res = p(input);
    if (!res) {
        return Result<U>(nullopt, input, 0);
    }
    Parser<U> next_p = f(std::move(*res.value));
    auto next_res = next_p(res.remaining);
    if (!next_res) {
        return Result<U>(nullopt, input, 0);
    }
    return Result<U>(std::move(*next_res.value), next_res.remaining, res.consumed + next_res.consumed);
}

template <typename T, typename U, typename F>
Parser<U> flat_map(const Parser<T>& p, F&& f) {
    return Parser<U>([p, f = std::forward<F>(f)](Input input) {
        return flat_map_impl(p, f, input);
    });
}

} // namespace Parser

#endif // COMBINATORS_H
