/*
 * MainApplication.cpp - Main QApplication handler
 *
 * Copyright (c) 2017-2017 Tres Finocchiaro <tres.finocchiaro/at/gmail.com>
 *
 * This file is part of HexStudio - https://HexStudio.io
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * General Public License for more details.
 *
 * You should have received a copy of the GNU General Public
 * License along with this program (see COPYING); if not, write to the
 * Free Software Foundation, Inc., 51 Franklin Street, Fifth Floor,
 * Boston, MA 02110-1301 USA.
 *
 */
#include "MainApplication.h"

#include <QDebug>
#include <QFileOpenEvent>
#include <QFileInfo>

#include "Engine.h"
#include "GuiApplication.h"
#include "MainWindow.h"
#include "Song.h"

namespace HexStudio::gui
{


MainApplication::MainApplication(int& argc, char** argv) :
	QApplication(argc, argv),
	m_queuedFile(),
	m_lastHandledProjectFile()
{
#if !defined(LMMS_BUILD_WIN32) && !defined(LMMS_BUILD_APPLE) && !defined(LMMS_BUILD_HAIKU)
	// Work around a bug of KXmlGui < 5.55
	// which breaks the recent files menu
	// https://bugs.kde.org/show_bug.cgi?id=337491
	for (auto child : children())
	{
		if (child->inherits("KCheckAcceleratorsInitializer"))
		{
			delete child;
		}
	}
#endif

#if defined(LMMS_BUILD_WIN32)
	installNativeEventFilter(this);
#endif
}

bool MainApplication::event(QEvent* event)
{
	switch(event->type())
	{
		case QEvent::FileOpen:
		{
			auto fileEvent = static_cast<QFileOpenEvent*>(event);
			const auto requestedFile = QFileInfo(fileEvent->file()).absoluteFilePath();
			if (requestedFile.isEmpty() ||
				requestedFile == QFileInfo(m_queuedFile).absoluteFilePath() ||
				!shouldHandleProjectFile(requestedFile))
			{
				return true;
			}

			// Handle the project file
			m_queuedFile = requestedFile;
			if(Engine::getSong())
			{
				const auto currentFile = QFileInfo(Engine::getSong()->projectFileName()).absoluteFilePath();
				if (!currentFile.isEmpty() && currentFile == m_queuedFile)
				{
					m_queuedFile.clear();
					return true;
				}

				if(getGUI()->mainWindow()->mayChangeProject(true))
				{
					qDebug() << "Loading file " << m_queuedFile;
					markProjectFileHandled(m_queuedFile);
					Engine::getSong()->loadProjectOnce(m_queuedFile);
					m_queuedFile.clear();
				}
				else
				{
					// A cancelled switch must not block a later FileOpen event for the same project.
					m_queuedFile.clear();
				}
			}
			else
			{
				qDebug() << "Queuing file " << m_queuedFile;
			}
			return true;
		}
		default:
			return QApplication::event(event);
	}
}

bool MainApplication::shouldHandleProjectFile(const QString& fileName)
{
	const auto requestedFile = QFileInfo(fileName).absoluteFilePath();
	if (requestedFile.isEmpty())
	{
		return false;
	}

	if (m_lastHandledProjectFile == requestedFile &&
		m_lastProjectFileEvent.isValid() &&
		m_lastProjectFileEvent.elapsed() < 5000)
	{
		return false;
	}

	if (Engine::getSong())
	{
		const auto currentFile = QFileInfo(Engine::getSong()->projectFileName()).absoluteFilePath();
		if (!currentFile.isEmpty() && currentFile == requestedFile)
		{
			markProjectFileHandled(requestedFile);
			return false;
		}
	}

	return true;
}

void MainApplication::markProjectFileHandled(const QString& fileName)
{
	const auto requestedFile = QFileInfo(fileName).absoluteFilePath();
	if (requestedFile.isEmpty())
	{
		return;
	}

	m_lastHandledProjectFile = requestedFile;
	m_lastProjectFileEvent.restart();
}

#ifdef LMMS_BUILD_WIN32
// Helper function for nativeEventFilter
bool MainApplication::win32EventFilter(MSG* msg, FilterResult* result)
{
	switch(msg->message)
	{
		case WM_STYLECHANGING:
			if (msg->wParam == static_cast<WPARAM>(GWL_EXSTYLE))
			{
				// Prevent plugins making the main window transparent
				STYLESTRUCT * style = reinterpret_cast<STYLESTRUCT *>(msg->lParam);
				if(!(style->styleOld & WS_EX_LAYERED))
				{
					style->styleNew &= ~WS_EX_LAYERED;
				}
				*result = 0;
				return true;
			}
			return false;
		default:
			return false;
	}
}

bool MainApplication::nativeEventFilter(const QByteArray& eventType,
					void* message, FilterResult* result)
{
	if(eventType == "windows_generic_MSG")
	{
		return win32EventFilter(static_cast<MSG*>(message), result);
	}
	return false;
}
#endif // LMMS_BUILD_WIN32


} // namespace HexStudio::gui
