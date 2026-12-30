#ifndef CARROW_H
#define CARROW_H
#pragma once

#include <QtGlobal>
#include <QList>

struct CArrow
{
    quint64 sourceId;
    quint64 targetId;
    void onMoveRequested(QList<quint64>& pending) const
    {
        pending.append(targetId);
    }


};

#endif // CARROW_H
