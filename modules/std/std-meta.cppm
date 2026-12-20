module;
#include <meta>
export module std:meta;

export namespace std {
namespace meta {
	using std::meta::info;
	using std::meta::info_range;
	using std::meta::identifier_of;
	using std::meta::display_string_of;
	using std::meta::size_of;
	using std::meta::align_of;
	using std::meta::offset_of;
	using std::meta::type_of;
	using std::meta::dealias;
	using std::meta::is_type;
	using std::meta::is_class_type;
	using std::meta::is_enum_type;
	using std::meta::is_integral_type;
	using std::meta::is_const;
	using std::meta::is_volatile;
	using std::meta::is_pointer_type;
	using std::meta::is_reference_type;
	using std::meta::is_nonstatic_data_member;
	using std::meta::is_enumerator;
	using std::meta::is_function;
	using std::meta::is_public;
	using std::meta::is_private;
	using std::meta::is_protected;
	using std::meta::is_virtual;
	using std::meta::nonstatic_data_members_of;
	using std::meta::static_data_members_of;
	using std::meta::member_functions_of;
	using std::meta::enumerators_of;
	using std::meta::bases_of;
	using std::meta::members_of;
}
}
