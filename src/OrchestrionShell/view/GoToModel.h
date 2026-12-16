/*
 * This file is part of Orchestrion.
 *
 * Copyright (C) 2026 Matthieu Hodgkinson
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <https://www.gnu.org/licenses/>.
 */
#pragma once

#include "OrchestrionCommon/OrchestrionIoc.h"
#include "OrchestrionSequencer/IOrchestrion.h"
#include "async/asyncable.h"
#include "project/iprojectsession.h"

#include <QObject>
#include <QString>
#include <QVariantList>

namespace dgk
{
/**
 * The Go to window: goes where what is typed says (see ParseGoTo), or to a
 * landmark of the score (a repeat, an ending, a change of key, of time or
 * of tempo, ...), as a click on the score would, the score scrolled to it.
 */
class GoToModel : public QObject,
                  public dgk::Injectable,
                  public muse::async::Asyncable
{
  Q_OBJECT

  dgk::Inject<mu::project::IProjectSession> projectSession{this};
  dgk::Inject<IOrchestrion> orchestrion{this};

  /**
   * The score's landmarks, in order: each `label` (where and what) and
   * `tick` (as written).
   */
  Q_PROPERTY(QVariantList landmarks READ landmarks NOTIFY landmarksChanged)
  /** Why the last go() went nowhere; empty if it went. */
  Q_PROPERTY(QString error READ error NOTIFY errorChanged)

public:
  explicit GoToModel(QObject *parent = nullptr);

  QVariantList landmarks() const;
  QString error() const;

  /** Goes where `text` says; false, and an error, if it can't. */
  Q_INVOKABLE bool go(const QString &text);
  /** Goes to a landmark's `tick`. */
  Q_INVOKABLE void goToLandmark(int tick);
  Q_INVOKABLE void clearError();

signals:
  void landmarksChanged();
  void errorChanged();

private:
  void updateLandmarks();
  void setError(const QString &);

  QVariantList m_landmarks;
  QString m_error;
};
} // namespace dgk
