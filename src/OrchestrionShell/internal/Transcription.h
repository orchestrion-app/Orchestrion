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

#include "OrchestrionSequencer/Performance.h"

#include <QString>
#include <QUrl>
#include <optional>
#include <vector>

namespace dgk
{
/** The version of a transcription file this version of Orchestrion reads. */
inline constexpr int kTranscriptionVersion = 1;

/**
 * A recording's notes, transcribed: what the automatic player plays the
 * score as (IOrchestrionSequencer::PlayPerformance).
 *
 * The file is JSON: {"version": 1, "performer": "<name>", "source": "<where
 * the recording is from>", "license": "<its licence>", "recording": {"url":
 * "<the audio file>", "page": "<its page>"}, "notes": [{"time": <s>,
 * "duration": <s>, "midi": <pitch>, "velocity": <0 to 127>}, ...],
 * "sustain": [{"time": <s>, "value": <0 to 1>}, ...]}, the sustain pedal
 * down from 0.5; source, licence, recording and sustain optional. Times
 * into the recording, the file at recording's url.
 */
QString TranscriptionPath(const QString &userDataPath, const QString &pieceId);

/** What such a file holds. */
struct Transcription
{
  Performance performance;
  QString performer;
  QString source;
  QString license;
  /**
   * The audio file transcribed, to listen to: empty if unknown, or not on a
   * site the app downloads from (Wikimedia Commons').
   */
  QUrl recordingUrl;
};

/** None if there is no such file, or not one this version reads. */
std::optional<Transcription> ReadTranscription(const QString &path);

/**
 * Whether there is a transcription there, and if so who played it (empty if
 * it doesn't say), without reading its notes into a Performance.
 */
std::optional<QString> TranscriptionPerformer(const QString &path);
} // namespace dgk
