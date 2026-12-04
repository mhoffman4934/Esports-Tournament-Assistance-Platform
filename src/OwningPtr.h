#ifndef ESPORTS_OWNING_PTR_H
#define ESPORTS_OWNING_PTR_H

#include <memory>

template <class T>
using OwningPtr = std::unique_ptr<T>;

									// One pointer owns the object. Destroying the owner deletes the object.
									// std::make_unique creates an owner. std::move transfers ownership.

#endif				 // ESPORTS_OWNING_PTR_H
