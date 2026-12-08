// SPDX-FileCopyrightText: 2026 Eike Hein <hein@kde.org>
// SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL

#include "PaneNode.h"
#include "TerminalSession.h"

#include <cmath>

namespace
{
void collectSessions(const Kwi::PaneNode *node, QList<Kwi::TerminalSession *> &sessions)
{
    if (auto *session = node->session()) {
        sessions.append(session);
    } else {
        collectSessions(node->first(), sessions);
        collectSessions(node->second(), sessions);
    }
}
}

namespace Kwi
{
PaneNode::PaneNode(TerminalSession *session)
    : m_session{session}
{
    session->setParent(this);
}

PaneNode::PaneNode(Qt::Orientation orientation, PaneNode *first, PaneNode *second)
    : m_first{first}
    , m_second{second}
    , m_orientation{orientation}
{
    first->setParent(this);
    second->setParent(this);
}

PaneNode *PaneNode::parentNode() const
{
    return qobject_cast<PaneNode *>(parent());
}

PaneNode *PaneNode::first() const
{
    return m_first;
}

PaneNode *PaneNode::second() const
{
    return m_second;
}

Qt::Orientation PaneNode::orientation() const
{
    return m_orientation;
}

qreal PaneNode::ratio() const
{
    return m_ratio;
}

void PaneNode::setRatio(qreal newRatio)
{
    if (!std::isfinite(newRatio) || newRatio <= 0 || newRatio >= 1 || qFuzzyCompare(m_ratio, newRatio)) {
        return;
    }

    m_ratio = newRatio;

    Q_EMIT ratioChanged();
}

TerminalSession *PaneNode::session() const
{
    return m_session;
}

QList<TerminalSession *> PaneNode::sessions() const
{
    QList<TerminalSession *> result;
    collectSessions(this, result);

    return result;
}
}
