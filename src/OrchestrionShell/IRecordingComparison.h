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

#include "OrchestrionSequencer/RecordingTimeline.h"

#include <async/channel.h>
#include <async/notification.h>
#include <modularity/imoduleinterface.h>

#include <QString>
#include <QUrl>
#include <memory>
#include <optional>

namespace dgk
{
/**
 * The recording the open piece's performance was transcribed from, listened
 * to, the score following it with its notes lit as the alignment has them
 * played: to compare the two by ear. Downloaded from where it is published
 * when first asked for, and kept.
 */
class IRecordingComparison : MODULE_GLOBAL_EXPORT_INTERFACE
{
  INTERFACE_ID(IRecordingComparison);

public:
  /** What is heard while comparing. */
  enum class Hearing
  {
    recording,
    /** Orchestrion playing the performance, along with the silent recording. */
    orchestrion,
    /** The two together (see splitEars). */
    both,
  };
  enum class State
  {
    idle,
    downloading,
    /** Downloaded, being decoded. */
    preparing,
    comparing,
  };

  virtual ~IRecordingComparison() = default;

  /**
   * The open piece's recording: the file at `url`, its seconds placed in the
   * score by `timeline`. Another piece or file stops a comparison; none (no
   * url, no timeline): nothing to compare with.
   */
  virtual void
  setRecording(std::optional<QString> pieceId, QUrl url,
               std::shared_ptr<const RecordingTimeline> timeline) = 0;
  virtual bool available() const = 0;
  virtual State state() const = 0;
  /** How much of it is downloaded, from 0 to 1; -1 if not known. */
  virtual double downloadProgress() const = 0;

  /**
   * Whether comparing is on: then play (IOrchestrionPlayer) starts the
   * comparison, from where the score is, rather than playing the score.
   */
  virtual bool switchedOn() const = 0;
  virtual void setSwitchedOn(bool) = 0;

  /** From where the score is (downloaded first, if need be). */
  virtual void start() = 0;
  virtual void stop() = 0;
  /** To where the score was moved, in the recording's seconds. */
  virtual void seek(double seconds) = 0;

  virtual Hearing hearing() const = 0;
  virtual void setHearing(Hearing) = 0;
  /**
   * Hearing both: the recording in the left ear, Orchestrion in the right,
   * each in mono; else the two in both ears.
   */
  virtual bool splitEars() const = 0;
  virtual void setSplitEars(bool) = 0;

  /** Its availability, state, hearing (ears too) or switch changed. */
  virtual muse::async::Notification changed() const = 0;
  virtual muse::async::Notification downloadProgressChanged() const = 0;
  /** It couldn't be downloaded or played: why, for the user. */
  virtual muse::async::Channel<QString> failed() const = 0;
};
} // namespace dgk
