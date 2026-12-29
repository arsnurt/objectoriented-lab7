#ifndef CSTORAGE_H
#define CSTORAGE_H
#pragma once

#include <cstddef>
#include <utility>
#include <vector>
#include <QObject>
#include <memory>

class CStorageEvents : public QObject
{
    Q_OBJECT

signals:
    void contentsChanged();
    void selectionChanged();
};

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
    CStorageEvents& events()
    {
        if (!events_) {
            events_ = std::make_unique<CStorageEvents>();
        }
        return *events_;
    }

    void notifyContentsChanged()
    {
        if (events_) {
            emit events_->contentsChanged();
        }
    }
    void replaceItems(CStorage&& replacement)
    {
        items_ = std::move(replacement.items_);
    }
    void notifySelectionChanged()
    {
        if (events_) {
            emit events_->selectionChanged();
        }
    }

private:
    std::vector<T> items_;
    std::unique_ptr<CStorageEvents> events_;
};

#endif // CSTORAGE_H
