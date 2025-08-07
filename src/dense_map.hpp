#pragma once

#include <utility>
#include <climits>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <iterator>
#include <memory>
#include <string>
#include <type_traits>
#include <limits>

namespace stel {

template <typename Key, typename Value> class DenseMap;
template <typename Key, typename Value> class DenseMapIterator;

template <typename T>
struct DenseMapTraits {
	static inline T get_tombstone_key() {
		static_assert(sizeof(T) == 0, "Must specialize DenseMapTraits for this type");
		return T{};
	}

	static inline T get_empty_key() {
		static_assert(sizeof(T) == 0, "Must specialize DenseMapTraits for this type");
		return T{};
	}
	
	static inline std::size_t get_hash_value(const T& val) {
		return std::hash<T>{}(val);
	}

	static inline bool is_equal(const T& lhs, const T& rhs) {
		return lhs == rhs;
	}
};

template <>
struct DenseMapTraits<int> {
	static inline int get_tombstone_key() { return std::numeric_limits<int>::max(); }
	static inline int get_empty_key() { return std::numeric_limits<int>::max() - 1; }
	static inline std::size_t get_hash_value(int val) { return std::hash<int>{}(val); }
	static inline bool is_equal(int lhs, int rhs) { return lhs == rhs; }
};

// A bucket in the hash table, contains key-value pair
//
template <typename Key, typename Value>
struct DenseMapPair {
	Key		first;
	Value	second;

	DenseMapPair() = default;
	template <typename K, typename V>
	DenseMapPair(K&& key, V&& value) 
		: first(std::forward<K>(key)), second(std::forward<V>(value)) { }

	Key& get_first() { return first; }
	const Key& get_first() const { return first; }
	Value& get_second() { return second; } 
	const Value& get_second() const { return second; }
};

// Iterator for the DenseMap 
// Skips over empty and tombstones entries
//
template <typename Key, typename Value>
class DenseMapIterator {
public:
	using iterator_category = std::forward_iterator_tag;
	using value_type = DenseMapPair<Key,Value>;
	using difference_type = std::ptrdiff_t;
	using pointer = value_type*;
	using reference = value_type&;

private:
	pointer ptr_;
	pointer end_;

	// Advance until we have a valid ptr that is not tombstone or empty
	void advance_to_valid() {

		const Key empty_key = DenseMapTraits<Key>::get_empty_key();
		const Key tombstone_key = DenseMapTraits<Key>::get_tombstone_key();

		while (ptr_ != end_ && 
				(DenseMapTraits<Key>::is_equal(ptr_->first, empty_key) ||
				 DenseMapTraits<Key>::is_equal(ptr_->first, tombstone_key))) {
			ptr_++;
		}
	}

public:
	DenseMapIterator() : ptr_(nullptr), end_(nullptr) { }
	DenseMapIterator(pointer ptr, pointer end) 
		: ptr_(ptr) , end_(end) 
	{
		advance_to_valid();
	}

	reference operator *() const { return *ptr_; }
	pointer operator ->() const { return ptr_; }

	DenseMapIterator& operator ++() {
		++ptr_;
		advance_to_valid();
		return *this;
	}

	DenseMapIterator operator ++(int) {
		DenseMapIterator tmp(*this);
		++(*this);
		return tmp;
	}

	bool operator ==(const DenseMapIterator& rhs) const {
		return ptr_ == rhs.ptr_;
	}

	bool operator !=(const DenseMapIterator& rhs) const { 
		return ptr_ != rhs.ptr_;
	}

	friend class DenseMap<Key,Value>;
};

template <typename Key, typename Value>
class DenseMap {
public:
	using key_type = Key;
	using mapped_type = Value;
	using value_type = DenseMapPair<Key,Value>;
	using size_type = std::size_t;
	using iterator = DenseMapIterator<Key,Value>;
	using const_iterator = const iterator;

private:

	static constexpr size_type min_buckets_ = 64;
	static constexpr size_type max_load_factor_numerator = 3;
	static constexpr size_type max_load_factor_denominator = 4;

	value_type* buckets_;
	size_type	num_of_tombstones_;
	size_type	num_of_empty_;
	size_type	num_of_buckets_;

	bool is_empty_(size_type idx) const {
		return DenseMapTraits<Key>::is_equal(buckets_[idx], 
				DenseMapTraits<Key>::get_empty_key());
	}
	
	bool is_tombstone_(size_type idx) const {
		return DenseMapTraits<Key>::is_equal(buckets_[idx], 
				DenseMapTraits<Key>::get_empty_key());
	}

	bool is_empty_or_tombstone_(size_type idx) const {
		return is_empty_(idx) || is_tombstone_(idx);
	}

	void init_empty_() {
		buckets_ = static_cast<value_type*>(
				std::aligned_alloc(alignof(value_type), sizeof(value_type) * num_of_buckets_));
		if (!buckets_) {
			throw std::bad_alloc();
		}

		// Initialize all buckets as empty
		//
		const Key empty_key = DenseMapTraits<Key>::get_empty_key();
		for (size_type i = 0; i < num_of_buckets_; i++) {
			new(&buckets_[i]) value_type();
			buckets_[i].first = empty_key;
		}
	}

public:
	DenseMap() 
		: buckets_(nullptr), num_of_tombstones_(0), num_of_empty_(0), num_of_buckets_(min_buckets_)
	{
		init_empty_();
	}

	~DenseMap() {
		if (buckets_) {
			for (size_type i = 0; i < num_of_buckets_; i++) {
				buckets_[i].~value_type();
			}
			std::free(buckets_);
		}
	}
};

} // namespace stel
  












