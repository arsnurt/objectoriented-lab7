#ifndef CSTORAGE_H
#define CSTORAGE_H
#pragma once

#include <cstddef>
#include <utility>
#include <vector>

template<class T>
class CStorage
{
public:
    void add(T item)
    {
        items_.push_back(std::move(item));
    }

    std::size_t size() const
    {
        return items_.size();
    }

    const T& at(std::size_t index) const
    {
        return items_.at(index);
    }

    T& at(std::size_t index)
    {
        return items_.at(index);
    }

    T takeAt(std::size_t index)
    {
        T item = std::move(items_.at(index));
        items_.erase(items_.begin() + index);
        return item;
    }

    template<class Predicate>
    void removeIf(Predicate shouldRemove)
    {
        std::size_t i = 0;
        while (i < items_.size()) {
            if (shouldRemove(items_[i])) {
                items_.erase(items_.begin() + i);
            } else {
                ++i;
            }
        }
    }

private:
    std::vector<T> items_;
};

#endif // CSTORAGE_H
