/*
 * Copyright 2025 NWChemEx-Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
#pragma once
#include <catch2/catch_approx.hpp>
#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>
#include <string>
#include <wtf/type_traits/type_traits.hpp>
#include <wtf/types.hpp>

namespace test_wtf {

/// The types that C++20 by default considers floating point types
using default_fp_types = wtf::default_fp_types;

/// Some types that C++20 by default does not consider floating point types
using not_fp_types = std::tuple<char, bool, std::string>;

/// To test custom floating point support we will define a simple FP type
class MyCustomFloat {
public:
    MyCustomFloat() : MyCustomFloat(0.0, "Zero initialized") {}
    MyCustomFloat(const MyCustomFloat&)            = default;
    MyCustomFloat(MyCustomFloat&&)                 = default;
    MyCustomFloat& operator=(const MyCustomFloat&) = default;
    MyCustomFloat& operator=(MyCustomFloat&&)      = default;
    MyCustomFloat(double v) : MyCustomFloat(v, "") {}
    MyCustomFloat(double v, std::string d) : value(v), desc(std::move(d)) {}

    bool operator==(const MyCustomFloat& other) const {
        return (value == other.value) && (desc == other.desc);
    }

private:
    double value;

    std::string desc;
};

/// A type which can only be explicitly constructed from a double, e.g., for
/// testing conversion policies which differ in whether they allow that
class ExplicitFloat {
public:
    explicit ExplicitFloat(double v) : value(v) {}

    double value;
};

} // namespace test_wtf

WTF_REGISTER_FP_TYPE(test_wtf::MyCustomFloat);

namespace test_wtf {

using all_fp_types =
  wtf::type_traits::tuple_append_t<default_fp_types, std::tuple<MyCustomFloat>>;

} // namespace test_wtf
