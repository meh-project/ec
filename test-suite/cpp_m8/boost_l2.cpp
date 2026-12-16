#include <boost/mp11/list.hpp>
#include <boost/mp11/algorithm.hpp>
#include <boost/smart_ptr/scoped_ptr.hpp>
#include <boost/smart_ptr/intrusive_ptr.hpp>
#include <boost/assert.hpp>
#include <cstdio>

struct Counter {
	int value;
	int refs;
	explicit Counter(int v) : value(v), refs(0) {}
};

inline void intrusive_ptr_add_ref(Counter* p) { ++p->refs; }
inline void intrusive_ptr_release(Counter* p) {
	if (--p->refs == 0) { delete p; }
}

template<class T> struct add_ptr { using type = T*; };

int main() {
	// 1. Boost.Mp11 metaprogramming
	using L1 = boost::mp11::mp_list<int, long, double>;
	using L2 = boost::mp11::mp_push_back<L1, char>;
	static_assert(boost::mp11::mp_size<L1>::value == 3, "mp_size L1");
	static_assert(boost::mp11::mp_size<L2>::value == 4, "mp_size L2");
	using T1 = boost::mp11::mp_at_c<L2, 3>;
	static_assert(sizeof(T1) == 1, "mp_at_c");

	// 2. boost::scoped_ptr
	boost::scoped_ptr<int> sp(new int(21));
	BOOST_ASSERT(sp && *sp == 21);
	sp.reset(new int(42));
	BOOST_ASSERT(*sp == 42);

	// 3. boost::intrusive_ptr (ADL ref-counting)
	int total = 0;
	{
		boost::intrusive_ptr<Counter> p1(new Counter(100));
		BOOST_ASSERT(p1->refs == 1);
		{
			boost::intrusive_ptr<Counter> p2 = p1;
			BOOST_ASSERT(p1->refs == 2);
			total = p2->value + *sp;
		}
		BOOST_ASSERT(p1->refs == 1);
	}

	std::printf("boost L2 ok size=%zu total=%d\n",
		static_cast<std::size_t>(boost::mp11::mp_size<L2>::value), total);
	return 0;
}
