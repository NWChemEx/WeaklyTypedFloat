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
#include <wtf/cast/detail_/convert_one.hpp>
#include <wtf/cast/detail_/restore.hpp>
#include <wtf/cast/policies.hpp>
#include <wtf/concepts/floating_point.hpp>
#include <wtf/concepts/wtf_float.hpp>
#include <wtf/fp/detail_/float_view_model.hpp>
#include <wtf/fp/float_base.hpp>
#include <wtf/types.hpp>
#include <wtf/warnings.hpp>

namespace wtf::fp {

/// The conversion policies wtf::fp::convert_to accepts. See
/// wtf::cast::policies for the definitions of Match, Convertible,
/// Constructible, and Widen.
namespace policies = wtf::cast::policies;

/** @brief Aliases an existing floating-point value.
 *
 *  @tparam FloatType The type of wtf::Float this acts like. Must satisfy the
 *                    concepts::WTFFloat concept.
 *
 *  Float objects are objects which own their floating-point data and allow
 *  the user to interact with it in a type-erased manner. By contrast, FloatView
 *  objects only alias their floating-point data.
 *
 *  While the need to alias a floating-point value vs. copying it may at first
 *  seem unnecessary, there is a very important application of FloatView
 *  objects: providing type-erased access to buffers of floating-point values.
 *  In other words, we can use FloatView objects like type-erased pointers!
 */
template<concepts::WTFFloat FloatType>
class FloatView : public FloatBase<FloatView<FloatType>> {
private:
    /// What is the type of *this
    using view_type = FloatView<FloatType>;

    /// What is the base type of *this?
    using base_type = FloatBase<view_type>;

    /// What is the type of a FloatView aliasing a const FloatType
    using const_view_type = FloatView<const FloatType>;

    /// Is this a view of `const Float` object?
    static constexpr bool is_const = std::is_const_v<FloatType>;

    /// Type aliasing @p T (possibly mutable)
    template<concepts::FloatingPoint T>
    using mutable_model = detail_::FloatViewModel<T>;

    /// Type aliasing a read-only model of @p T
    template<concepts::FloatingPoint T>
    using const_model = detail_::FloatViewModel<const T>;

    /// Helps work out the const-correct model type for @p T
    template<concepts::FloatingPoint T>
    using model_type =
      std::conditional_t<is_const, const_model<T>, mutable_model<T>>;

public:
    /// The type of wtf::Float object *this is aliasing
    using float_type = FloatType;

    /// The type of the type-erased holder
    using holder_type = detail_::FloatViewHolder<FloatType>;

    /// Add types from holder_type to API
    ///@{
    using holder_pointer = typename holder_type::holder_pointer;
    using string_type    = typename holder_type::string_type;
    using rtti_type      = typename base_type::rtti_type;
    ///@}

    /** @brief Creates a FloatView that aliases @p value.
     *
     *  @tparam T The type of floating-point value being aliased. Must satisfy
     *            the concepts::FloatingPoint concept.
     *
     *  @note This constructor can NOT be used like `FloatView fview(3.14)`
     *        because @p value must be an lvalue so that we can take its
     *        address. You will get a compiler error if you try to do this or
     *        something similar.
     *
     *  This constructor will create a new FloatView object that aliases
     *  @p value. If the value of @p value is changed through other means (e.g.,
     *  directly modifying the variable that was passed in) then the change will
     *  be reflected when accessing the value through *this. Similarly, changing
     *  the value through *this will change the original variable.
     *
     *  @param[in] value The floating-point value to be aliased.
     *
     *  @throw std::bad_alloc if memory for the internal holder can not be
     *                        allocated. Strong throw guarantee.
     */
    template<concepts::FloatingPoint T>
    FloatView(T& value) : m_pfloat_(std::make_unique<model_type<T>>(&value)) {}

    /// Common ctor used once the holder is created
    FloatView(holder_pointer pfloat) : m_pfloat_(std::move(pfloat)) {}

    /** @brief Implicitly converts a Float object into a view.
     *
     *  This ctor is implements the automatic conversion from Float to
     *  FloatView.
     *
     *  @param[in] value The Float object to convert. The constructed FloatView
     *                   will alias the state in @p value.
     *
     *  @throw std::bad_alloc if memory for the internal holder can not be
     *                       allocated. Strong throw guarantee.
     */
    FloatView(FloatType& value) : FloatView(value.as_view()) {}

    /** @brief Implicit conversion to a read-only alias.
     *
     *  @tparam FloatType2 The type of Float being aliased by @p other. This
     *                     ctor wil only participate in overload resolution if
     *                     FloatType is const-qualified and FloatType2 is not.
     *
     *  This ctor can be used to convert FloatView<Float> objects into
     *  FloatView<const Float> objects. This in turn allows us to pass
     *  FloatView<Float> objects to functions that expect
     *  FloatView<const Float> objects, without having to explicitly convert
     *  them.
     *
     *  @param[in] other The other FloatView to convert. The constructed
     *                   FloatView will alias the same floating-point value as
     *                   @p other.
     *
     * @throw std::bad_alloc if memory for the internal holder can not be
     *                       allocated. Strong throw guarantee.
     */
    template<concepts::WTFFloat FloatType2>
        requires(std::is_const_v<FloatType> && !std::is_const_v<FloatType2>)
    FloatView(const FloatView<FloatType2>& other) :
      m_pfloat_(other.m_pfloat_->const_clone()) {}

    /** @brief Creates a new FloatView by copying @p other.
     *
     *  A FloatView created by copying @p other will alias the same floating-
     *  point value as @p other. Thus the copy is NOT a deep copy.
     *
     *  @param[in] other The other FloatView to copy.
     *
     *  @throw std::bad_alloc if memory for the internal holder can not be
     *                        allocated. Strong throw guarantee.
     */
    FloatView(const FloatView& other) : m_pfloat_(other.m_pfloat_->clone()) {}

    /** @brief Move-constructs a new FloatView by stealing @p other 's state.
     *
     *  After the move, @p other will be in a valid but unspecified state.
     *
     *  @param[in,out] other The other FloatView to move from. After the move,
     *                       @p other will be in a valid but unspecified state.
     *
     *  @throw None No throw guarantee.
     */
    FloatView(FloatView&& other) noexcept = default;

    /** @brief Overrides the state of *this with a copy of @p other.
     *
     *  This method will change the FP value aliased by *this to be the same
     *  instance as that aliased by @p other. Thus this is NOT a deep copy.
     *
     *  @param[in] other The other FloatView to copy from.
     *
     *  @return A reference to *this.
     *
     *  @throw std::bad_alloc if memory for the internal holder can not be
     *                        allocated. Strong throw guarantee.
     */
    FloatView& operator=(const FloatView& other);

    /** @brief Overrides the state of *this by stealing the state of @p other.
     *
     *  After the move, @p other will be in a valid but unspecified state.
     *
     *  @param[in,out] other The other FloatView to move from. After the move,
     *                       @p other will be in a valid but unspecified state.
     *
     *  @return A reference to *this.
     *
     *  @throw None No throw guarantee.
     */
    FloatView& operator=(FloatView&& other) noexcept = default;

    /** @brief Sets the aliased value to @p other.
     *
     *  This method does NOT alias other. It actually sets the aliased value
     *  to @p other.
     *
     *  @param[in] other The new value to set the aliased value to.
     *
     *  @return A reference to *this.
     *
     *  @throw std::runtime_error if the type of @p other does not match. Strong
     *                            throw guarantee.
     */
    template<concepts::FloatingPoint T>
    FloatView& operator=(T other);

    /** @brief Changes the aliased value to @p other.
     *
     *  @tparam OtherFloatType The type of the Float object being assigned from.
     *                         Must satisfy the concepts::WTFFloat concept.
     *
     *  This method does NOT make *this alias the value held by @p other (if you
     *  want that behavior do `*this = other.as_view()`). Instead, this method
     *  will change the value aliased by *this to be equal to the value wrapped
     *  by @p other.
     *
     *  @param[in] other The other Float object to copy the value from.
     *
     *  @return A reference to *this, after changing the aliased value.
     *
     *  @throw std::invalid_argument if the type of the value held by @p other
     *                               is not the same as that aliased by *this.
     *                               Strong throw guarantee.
     */
    template<concepts::WTFFloat OtherFloatType>
    FloatView& operator=(OtherFloatType& other) {
        m_pfloat_->change_value(*(other.as_view().m_pfloat_));
        return *this;
    }

    // -------------------------------------------------------------------------
    // Utility methods
    // -------------------------------------------------------------------------

    /** @brief Causes *this to alias the value previously aliased by @p other.
     *
     *  This method swaps the state of *this with that of @p other. After the
     *  operation *this will alias the value that @p other did before the
     *  operation and @p other will alias the value that *this did before the
     *  operation.
     *
     *  @param[in,out] other The other FloatView to swap with *this. After the
     *                       operation @p other will alias the value that *this
     *                       had aliased before the call.
     *
     *  @throw None No throw guarantee.
     */
    void swap(FloatView& other) noexcept { m_pfloat_.swap(other.m_pfloat_); }

    /** @brief Determines if two FloatViews alias value equal values.
     *
     *  @tparam OtherFloatType The type of Float being aliased by @p other.
     *                         Must satisfy the concepts::WTFFloat concept.
     *
     *  This method does NOT check if *this and @p other alias the same
     *  floating-point value. Instead it checks if the values they alias compare
     *  value equal using operator==. The definition of value equality depends
     *  on the types being compared, but in general will be bitwise equality for
     *  built-in floating-point types (and should realistically be implemented
     *  similarly for user-defined types as well).
     *
     *  @note If *this and @p other alias different types, the comparison will
     *        be false.
     *
     *  @param[in] other The other FloatView to compare against *this.
     *
     *  @return True if the values aliased by *this and @p other compare equal,
     *          false otherwise.
     *
     *  @throw None No throw guarantee.
     */
    template<concepts::WTFFloat OtherFloatType>
    bool operator==(const FloatView<OtherFloatType>& other) const;

    /** @brief Determines if the aliased value is value equal @p other.
     *
     *  @tparam T The type of floating-point value being compared against. Must
     *            satisfy the concepts::FloatingPoint concept.
     *
     *  This method will compare the aliased value to @p other using operator==.
     *  The definition of value equality depends on the types being compared,
     *  but in general will be bitwise equality for built-in floating-point
     *  types (and should realistically be implemented similarly for user-
     *  defined types as well).
     *
     *  @param[in] other The floating-point value to compare against the aliased
     *                   value.
     *
     *  @return True if the aliased value and @p other compare equal, false
     *          otherwise.
     *
     *  @throw None No throw guarantee.
     */
    template<concepts::FloatingPoint T>
    bool operator==(const T& other) const;

    /** @brief Determines if the aliased values are different.
     *
     *  @tparam OtherFloatType The type of Float being aliased by @p other.
     *                         Must satisfy the concepts::WTFFloat concept.
     *
     *  This method defines different as not value equal, i.e., this method
     *  simply negates the result of operator==. See operator== for more
     *  details.
     *
     *  @param[in] other The other FloatView to compare against *this.
     *
     *  @return False if the values aliased by *this and @p other compare equal
     *          and true otherwise.
     *
     *  @throw None no throw guarantee.
     */
    template<concepts::WTFFloat OtherFloatType>
    bool operator!=(const FloatView<OtherFloatType>& other) const {
        return !(*this == other);
    }

    /** @brief Un-type-erases the held value and returns it.
     *
     *  @tparam T The type of floating-point value to return. Up to type
     *            qualifiers must satisfy the concepts::FloatingPoint concept.
     *
     *  This method is used to un-type-erase the held floating-point value. Its
     *  use is a bit clunky, but it is necessary to invoke it with the
     *  "template" keyword. It is instead recommended that users use the
     *  float_cast<T>() free function instead.
     *
     *  @return The held floating-point value as type T.
     *
     *  @throw std::runtime_error if the held value can not be cast to T. Strong
     *                            throw guarantee.
     */
    template<typename T>
        requires concepts::FloatingPoint<std::decay_t<T>>
    T value();

    /** @brief Un-type-erases the held value and returns it.
     *
     *  @tparam T The type of floating-point value to return. Must satisfy the
     *            concepts::FloatingPoint concept and be either const-qualified
     *            or unmodified.
     *
     *  This method is used to un-type-erase the held floating-point value. Its
     *  use is a bit clunky, but it is necessary to invoke it with the
     *  "template" keyword. It is instead recommended that users use the
     *  float_cast<T>() free function instead.
     *
     *  @return The held floating-point value as type T.
     *
     *  @throw std::runtime_error if the held value can not be cast to T. Strong
     *                            throw guarantee.
     */
    template<typename T>
        requires(concepts::FloatingPoint<std::decay_t<T>> &&
                 (concepts::ConstQualified<T> || concepts::Unmodified<T>))
    T value() const;

    /** @brief Provides a string representation of the held value.
     *
     *  If *this is not holding a value, an empty string is returned.
     *
     *  @return A string representation of the held value.
     *
     *  @throw ??? Throws if converting the held value to a string throws.
     *             Strong throw guarantee.
     */
    string_type to_string() const {
        return is_holding_() ? m_pfloat_->to_string() : string_type{};
    }

private:
    template<concepts::WTFFloat FloatType2>
    friend class FloatView;

    template<concepts::FloatingPoint T>
    friend auto make_float_view(T& value)
      -> FloatView<std::conditional_t<std::is_const_v<T>, const Float, Float>>;

    template<typename TupleType, typename Visitor, typename... Args>
    friend auto visit_float_view(Visitor&& visitor, Args&&... args)
      -> decltype(detail_::visit_float_view_model<TupleType>(
        std::forward<Visitor>(visitor), (args.holder_())...));

    template<typename T, typename Policy, typename TupleType>
    friend T convert_to(FloatView<const Float> f);

    /// Determines if *this is holding a value or not
    bool is_holding_() const noexcept { return m_pfloat_ != nullptr; }

    auto& holder_() { return *m_pfloat_; }
    const auto& holder_() const { return *m_pfloat_; }

    /** @brief Returns the RTTI of the held float.
     *
     *  This method returns the RTTI information for the floating-point type.
     *  If *this does not hold a value, the RTTI information will describe a
     *  nullptr_t type.
     *
     *  @return The RTTI for the held floating-point type.
     *
     *  @throw std::bad_alloc if there is a problem creating the type info.
     *                        Strong throw guarantee.
     */
    rtti_type type_info_() const override {
        return is_holding_() ? m_pfloat_->type() :
                               rtti::wtf_typeid<std::nullptr_t>();
    }

    /// The holder object
    holder_pointer m_pfloat_;
};

/** @brief Helper function for unwrapping a FloatView object.
 *
 *  @related FloatView
 *
 *  @tparam T The type of floating-point value to return. Up to type qualifiers
 *            must satisfy the concepts::FloatingPoint concept. The user must
 *            provide this template type parameter explicitly.
 *  @tparam FloatType The type of wtf::Float being aliased by @p fview. The
 *            compiler will deduce this type parameter.
 *
 *  This function calls FloatView<FloatType>::value<T>() internally, but affords
 *  the user a cleaner syntax for unwrapping the held floating-point value.
 *
 *  @param[in] fview The FloatView to unwrap. Taken by copy to allow passing
 *                   in rvalues.
 *
 *  @return The held floating-point value as type T.
 *
 *  @throw std::runtime_error if the held value can not be cast to T. Strong
 */
template<typename T, concepts::WTFFloat FloatType>
    requires concepts::FloatingPoint<std::decay_t<T>>
IGNORE_DANGLING_REFERENCE T float_cast(FloatView<FloatType> fview) {
    return fview.template value<T>();
}

/** @brief Policy-driven, always-by-value conversion of a held value to type
 *         @p T.
 *
 *  @related FloatView
 *
 *  Unlike float_cast, which requires @p T to exactly match the held type
 *  (up to cv-qualification) and may return a mutable alias into the held
 *  storage, convert_to always returns a newly-constructed value and lets
 *  @p Policy decide whether/how to convert the held value to @p T. See
 *  docs/source/developer/conversion.rst for the full design and the
 *  built-in policies (wtf::fp::policies::Match, Convertible, Constructible,
 *  Widen).
 *
 *  @tparam T The type to convert the held value to.
 *  @tparam Policy The conversion policy to use. Must expose
 *                 `static std::optional<T> convert<T, U>(U&& value)`.
 *                 Defaults to policies::Match (only exact-type conversions,
 *                 the same check float_cast performs).
 *  @tparam TupleType A std::tuple of candidate floating-point types to try.
 *                    Defaults to wtf::default_fp_types.
 *
 *  @param[in] f The FloatView to convert. Taking a `FloatView<const Float>`
 *               by value lets this same function accept a `Float` directly
 *               too, via Float's existing implicit conversion to
 *               `FloatView<const Float>`.
 *
 *  @return The converted value.
 *
 *  @throw std::runtime_error if @p f does not hold one of the types in
 *                            @p TupleType, or if @p Policy declines to
 *                            convert the held value to @p T. Strong throw
 *                            guarantee.
 */
template<typename T, typename Policy = policies::Match,
         typename TupleType = wtf::default_fp_types>
T convert_to(FloatView<const Float> f) {
    return wtf::cast::detail_::convert_one<T, Policy, detail_::FloatViewModel,
                                           TupleType>(f.holder_());
}

/** @brief Helper function for creating a FloatView.
 *
 *  @related FloatView
 *
 *  @tparam T The type of floating-point value being aliased. Must satisfy
 *            the concepts::FloatingPoint concept.
 *
 *  This function creates a FloatView object that aliases @p value. It is a
 *  thin wrapper around the constructor of FloatView. The main advantage of
 *  using this function is that the compiler can deduce the template type
 *  parameter, making the syntax cleaner.
 *
 *  @param[in] value The floating-point value to be aliased.
 *
 *  @return A FloatView object that aliases @p value.
 *
 *  @throw std::bad_alloc if memory for the internal holder can not be
 *                        allocated. Strong throw guarantee.
 */
template<concepts::FloatingPoint T>
auto make_float_view(T& value)
  -> FloatView<std::conditional_t<std::is_const_v<T>, const Float, Float>> {
    auto pmodel = std::make_unique<detail_::FloatViewModel<T>>(&value);
    constexpr bool is_const = std::is_const_v<T>;
    using float_type        = std::conditional_t<is_const, const Float, Float>;
    return FloatView<float_type>(value);
}

// -----------------------------------------------------------------------------
// Inline implementations
// -----------------------------------------------------------------------------

template<concepts::WTFFloat FloatType>
FloatView<FloatType>& FloatView<FloatType>::operator=(const FloatView& other) {
    if(this != &other) {
        FloatView temp(other);
        swap(temp);
    }
    return *this;
}

template<concepts::WTFFloat FloatType>
template<concepts::FloatingPoint T>
FloatView<FloatType>& FloatView<FloatType>::operator=(T other) {
    using clean_t      = std::decay_t<T>;
    using derived_type = detail_::FloatViewModel<clean_t>;
    auto pderived      = dynamic_cast<derived_type*>(m_pfloat_.get());
    if(pderived == nullptr) {
        throw std::runtime_error("wtf::FloatView::operator=: bad cast");
    }
    *(pderived->data()) = other;
    return *this;
}

template<concepts::WTFFloat FloatType>
template<concepts::WTFFloat OtherFloatType>
bool FloatView<FloatType>::operator==(
  const FloatView<OtherFloatType>& other) const {
    if constexpr(!std::is_same_v<FloatType, OtherFloatType>) {
        return const_view_type(*this) == const_view_type(other);
    } else {
        return m_pfloat_->are_equal(*other.m_pfloat_);
    }
}

template<concepts::WTFFloat FloatType>
template<concepts::FloatingPoint T>
bool FloatView<FloatType>::operator==(const T& other) const {
    if(m_pfloat_->template is_type<T>() ||
       m_pfloat_->template is_type<const T>()) {
        return float_cast<const T&>(*this) == other;
    }
    return false;
}

template<concepts::WTFFloat FloatType>
template<typename T>
    requires concepts::FloatingPoint<std::decay_t<T>>
T FloatView<FloatType>::value() {
    using clean_t = std::decay_t<T>;
    using fp_type = std::conditional_t<is_const, const clean_t, clean_t>;
    auto& model = wtf::cast::detail_::restore<detail_::FloatViewModel, fp_type>(
      *m_pfloat_, "wtf::FloatView::value: bad cast");
    return *model.data();
}

template<concepts::WTFFloat FloatType>
template<typename T>
    requires(concepts::FloatingPoint<std::decay_t<T>> &&
             (concepts::ConstQualified<T> || concepts::Unmodified<T>))
T FloatView<FloatType>::value() const {
    using clean_t = std::decay_t<T>;
    using fp_type = std::conditional_t<is_const, const clean_t, clean_t>;
    auto& model = wtf::cast::detail_::restore<detail_::FloatViewModel, fp_type>(
      *m_pfloat_, "wtf::FloatView::value: bad cast");
    return *model.data();
}

/** @brief Wraps the process of visiting zero or more FloatView objects.
 *
 *  @relates FloatView
 *
 *  @tparam TupleType A std::tuple of floating-point types to try. Must be
 *                    provided by the caller.
 *  @tparam Visitor The type of the visitor to call. Must be a callable object.
 *                 Will be inferred by the compiler.
 *  @tparam Args The cv-qualified FloatView objects to type-restore. Will be
 *               inferred by the compiler.
 *
 *  This is the FloatView analog of wtf::fp::visit_float. See that function's
 *  documentation for more details.
 *
 *  @return The result of invoking @p visitor with the type-restored aliased
 *          values.
 *
 *  @throw std::runtime_error if none of the types in @p TupleType match the
 *                            type aliased by @p args. Strong throw guarantee.
 */
template<typename TupleType, typename Visitor, typename... Args>
auto visit_float_view(Visitor&& visitor, Args&&... args)
  -> decltype(detail_::visit_float_view_model<TupleType>(
    std::forward<Visitor>(visitor), (args.holder_())...)) {
    return detail_::visit_float_view_model<TupleType>(
      std::forward<Visitor>(visitor), (args.holder_())...);
}

} // namespace wtf::fp
