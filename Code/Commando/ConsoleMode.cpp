/*
**	Command & Conquer Renegade(tm)
**	Copyright 2025 Electronic Arts Inc.
**	Copyright 2025-2027 OpenW3D Contributors
**
**	This program is free software: you can redistribute it and/or modify
**	it under the terms of the GNU General Public License as published by
**	the Free Software Foundation, either version 3 of the License, or
**	(at your option) any later version.
**
**	This program is distributed in the hope that it will be useful,
**	but WITHOUT ANY WARRANTY; without even the implied warranty of
**	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
**	GNU General Public License for more details.
**
**	You should have received a copy of the GNU General Public License
**	along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

/***********************************************************************************************
 ***                            Confidential - Westwood Studios                              ***
 ***********************************************************************************************
 *                                                                                             *
 *                 Project Name : Commando                                                     *
 *                                                                                             *
 *                     $Archive:: /Commando/Code/Commando/ConsoleMode.cpp                     $*
 *                                                                                             *
 *                      $Author:: Bhayes                                                      $*
 *                                                                                             *
 *                     $Modtime:: 1/21/03 11:09a                                              $*
 *                                                                                             *
 *                    $Revision:: 12                                                          $*
 *                                                                                             *
 *---------------------------------------------------------------------------------------------*
 * Functions:                                                                                  *
 * - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */

#include "ConsoleMode.h"
#include "consolefunction.h"
#include "wwdebug.h"
#include "conio.h"
#include "slavemaster.h"
#include <stdio.h>
#include "systimer.h"
#include "widestring.h"
#include "vector3.h"
#include "cnetwork.h"
#include "textdisplay.h"
#include "console.h"
#include "crc.h"
#include "buildnum.h"
#include "init.h"
#include "gamesideservercontrol.h"
#include "specialbuilds.h"
#include "ServerSettings.h"
#include <limits>
#include <filesystem>
#include <chrono>
#include <regex>
#ifdef FREEDEDICATEDSERVER
#include "console/ConsoleHost.h"
#include "gamedata.h"
#endif

/*
** Single instance of console.
*/
ConsoleModeClass ConsoleBox;

/*
** Console title bar text
*/
#define MASTER_TITLE_BASE "Renegade Master Server"
#define SLAVE_TITLE_BASE "Renegade Slave Server"

#define MASTER_COLORS (FOREGROUND_GREEN | FOREGROUND_BLUE | FOREGROUND_INTENSITY | BACKGROUND_BLUE)
#define SLAVE_COLORS	 (BACKGROUND_GREEN | BACKGROUND_RED | BACKGROUND_BLUE)

/***********************************************************************************************
 * ConsoleModeClass::ConsoleModeClass -- Class constructor                                     *
 *                                                                                             *
 *                                                                                             *
 *                                                                                             *
 * INPUT:    Nothing                                                                           *
 *                                                                                             *
 * OUTPUT:   Nothing                                                                           *
 *                                                                                             *
 * WARNINGS: None                                                                              *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   12/17/2001 5:00PM ST : Created                                                            *
 *=============================================================================================*/
ConsoleModeClass::ConsoleModeClass(void)
{
	ConsoleOutputHandle = INVALID_HANDLE_VALUE;
	ConsoleInputHandle = INVALID_HANDLE_VALUE;
	LastKeypressTime = 0;
	Pos = 1;
	IsExclusive = false;
	LastProfileCRC = 0;
	LastProfilePrint = 0;
	ProfileMode = false;
}


/***********************************************************************************************
 * ConsoleModeClass::~ConsoleModeClass -- Class destructor                                     *
 *                                                                                             *
 *                                                                                             *
 *                                                                                             *
 * INPUT:    Nothing                                                                           *
 *                                                                                             *
 * OUTPUT:   Nothing                                                                           *
 *                                                                                             *
 * WARNINGS: None                                                                              *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   12/17/2001 5:01PM ST : Created                                                            *
 *=============================================================================================*/
ConsoleModeClass::~ConsoleModeClass(void)
{
	if (ConsoleOutputHandle != INVALID_HANDLE_VALUE) {
		FreeConsole();
		ConsoleOutputHandle = INVALID_HANDLE_VALUE;
	}
}


/***********************************************************************************************
 * ConsoleModeClass::Init -- Enable console mode - start up a console                          *
 *                                                                                             *
 *                                                                                             *
 *                                                                                             *
 * INPUT:    Nothing                                                                           *
 *                                                                                             *
 * OUTPUT:   Nothing                                                                           *
 *                                                                                             *
 * WARNINGS: None                                                                              *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   12/17/2001 5:01PM ST : Created                                                            *
 *=============================================================================================*/
void ConsoleModeClass::Init(void)
{
#ifdef FREEDEDICATEDSERVER
	if (Host) {
		Print("Renegade Free Dedicated Server ");
		Print("v%s %s-%s %s\n", BuildInfoClass::Get_Build_Version_String(), BuildInfoClass::Get_Build_Commit_String(), BuildInfoClass::Get_Build_Number_String(), BuildInfoClass::Get_Build_Date_String());
		Print("Console mode active\n");
		return;
	}
#endif
	if (ConsoleOutputHandle == INVALID_HANDLE_VALUE) {

		/*
		** Create a console.
		*/
		if (AllocConsole()) {

			/*
			** Get the input and output handles.
			*/
			ConsoleOutputHandle = GetStdHandle(STD_OUTPUT_HANDLE);
			WWASSERT(ConsoleOutputHandle != INVALID_HANDLE_VALUE);

			ConsoleInputHandle = GetStdHandle(STD_INPUT_HANDLE);
			WWASSERT(ConsoleInputHandle != INVALID_HANDLE_VALUE);


			/*
			** Set the size of the console buffer.
			*/
			COORD coord;
			coord.X=80;
			coord.Y=4192;
			SetConsoleScreenBufferSize(ConsoleOutputHandle, coord);
			DWORD written = 0;
			coord.X=0;
			coord.Y=0;

			/*
			** Use different colors for master and slaves.
			*/
			if (!SlaveMaster.Am_I_Slave()) {
				FillConsoleOutputAttribute(ConsoleOutputHandle, MASTER_COLORS, 4192*50, coord, &written);
				SetConsoleTextAttribute(ConsoleOutputHandle, MASTER_COLORS);
			} else {
				FillConsoleOutputAttribute(ConsoleOutputHandle, SLAVE_COLORS, 4192*50, coord, &written);
				SetConsoleTextAttribute(ConsoleOutputHandle, SLAVE_COLORS);
			}

			/*
			** Set the text in the console title bar.
			*/
			Set_Title(nullptr, nullptr);

			/*
			** Get an HWND for the console window.
			*/
			ConsoleWindow = FindWindowA("ConsoleWindowClass", Title);

			/*
			** Bring up the console window to the foreground.
			*/
			SetForegroundWindow(ConsoleWindow);

			/*
			** Print up version info.
			*/
			unsigned int version_major = 1;
			unsigned int version_minor = 0;
			Get_Version_Number(&version_major, &version_minor);
#ifdef FREEDEDICATEDSERVER
			Print("Renegade Free Dedicated Server ");
#else  //FREEDEDICATEDSERVER
			Print("Renegade ");
#endif //FREEDEDICATEDSERVER
			Print("v%s %s-%s %s\n", BuildInfoClass::Get_Build_Version_String(), BuildInfoClass::Get_Build_Commit_String(), BuildInfoClass::Get_Build_Number_String(), BuildInfoClass::Get_Build_Date_String());
			Print("Console mode active\n");

			LastKeypressTime = 0;
		}
	}
}





/***********************************************************************************************
 * ConsoleModeClass::Get_Slave_Window_By_Title -- Look for a slave window                      *
 *                                                                                             *
 *                                                                                             *
 *                                                                                             *
 * INPUT:    Login name of slave                                                               *
 *           Settings file name of slave                                                       *
 *                                                                                             *
 * OUTPUT:   HWND of slave window                                                              *
 *                                                                                             *
 * WARNINGS: None                                                                              *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   2/4/2002 1:21PM ST : Created                                                              *
 *=============================================================================================*/
HWND ConsoleModeClass::Get_Slave_Window_By_Title(char *name, char *settings)
{
	StringClass title = Compose_Window_Title(name, settings, true);
	HWND window = FindWindowA("ConsoleWindowClass", title.Peek_Buffer());
	return(window);
}


/***********************************************************************************************
 * ConsoleModeClass::Compose_Window_Title -- Build a window title string from name and settings*
 *                                                                                             *
 *                                                                                             *
 *                                                                                             *
 * INPUT:    Login name                                                                        *
 *           Settings file name                                                                *
 *                                                                                             *
 * OUTPUT:   StringClass containing full title bar string                                      *
 *                                                                                             *
 * WARNINGS: None                                                                              *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   2/4/2002 1:19PM ST : Created                                                              *
 *=============================================================================================*/
StringClass ConsoleModeClass::Compose_Window_Title(char *name, char *settings, bool slave)
{
	char title[256];

	if (!slave) {
		strcpy(title, MASTER_TITLE_BASE);
	} else {
		strcpy(title, SLAVE_TITLE_BASE);
	}
	if (name) {
		strcat(title, " - ");
		strcat(title, name);
	}

	if (settings) {
		strcat(title, " - ");
		strcat(title, settings);
	}
	return(StringClass(title));
}



/***********************************************************************************************
 * ConsoleModeClass::Set_Title -- Sets the text in the console title bar                       *
 *                                                                                             *
 *                                                                                             *
 *                                                                                             *
 * INPUT:    Base text                                                                         *
 *           Name of settings file                                                             *
 *                                                                                             *
 * OUTPUT:   Nothing                                                                           *
 *                                                                                             *
 * WARNINGS: None                                                                              *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   12/17/2001 5:03PM ST : Created                                                            *
 *=============================================================================================*/
void ConsoleModeClass::Set_Title(char *name, char *settings)
{
	if (Host) return;
	if (ConsoleOutputHandle) {
		StringClass title = Compose_Window_Title(name, settings, SlaveMaster.Am_I_Slave());
		strcpy(Title, title.Peek_Buffer());
		SetConsoleTitleA(Title);
	}
}




/***********************************************************************************************
 * ConsoleModeClass::Print -- Formatted print to console box                                   *
 *                                                                                             *
 *                                                                                             *
 *                                                                                             *
 * INPUT:    string                                                                            *
 *           format specifiers                                                                 *
 *                                                                                             *
 * OUTPUT:   Nothing                                                                           *
 *                                                                                             *
 * WARNINGS: None                                                                              *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   12/17/2001 5:04PM ST : Created                                                            *
 *=============================================================================================*/
void ConsoleModeClass::Print(char const * string, ...)
{
	if (Host || ConsoleOutputHandle != INVALID_HANDLE_VALUE) {
		char buffer[8192];

		va_list va;

		va_start(va, string);
		u_vsnprintf_n(buffer, sizeof(buffer), string, va);
		va_end(va);

		/*
		** Have to use '%s' here or we end up doing the formatting twice.
		*/
		cprintf("%s", buffer);
		Log_To_Disk(buffer);
		//WWDEBUG_SAY((buffer));
		Apply_Attributes();
	}
}


/***********************************************************************************************
 * ConsoleModeClass::Print_Maybe -- Formatted print to console box if not busy                 *
 *                                                                                             *
 *                                                                                             *
 *                                                                                             *
 * INPUT:    string                                                                            *
 *           format specifiers                                                                 *
 *                                                                                             *
 * OUTPUT:   Nothing                                                                           *
 *                                                                                             *
 * WARNINGS: None                                                                              *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   12/17/2001 5:04PM ST : Created                                                            *
 *=============================================================================================*/
void ConsoleModeClass::Print_Maybe(char const * string, ...)
{
	if (string && !ProfileMode) {

		char buffer[8192];
		va_list va;
		va_start(va, string);
		u_vsnprintf_n(buffer, sizeof(buffer), string, va);
		va_end(va);
		Log_To_Disk(buffer);

		if (Host || (Pos == 1 && (TIMEGETTIME() - LastKeypressTime > 5 * 1000) && ConsoleOutputHandle != INVALID_HANDLE_VALUE)) {

			/*
			** Have to use '%s' here or we end up doing the formatting twice.
			*/
			cprintf("%s", buffer);
			//WWDEBUG_SAY((buffer));
			Apply_Attributes();
		}
	}
}


/***********************************************************************************************
 * ConsoleModeClass::Static_Print_Maybe -- Static version of Print_Maybe                       *
 *                                                                                             *
 *                                                                                             *
 *                                                                                             *
 * INPUT:    String                                                                            *
 *                                                                                             *
 * OUTPUT:   Nothing                                                                           *
 *                                                                                             *
 * WARNINGS: None                                                                              *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   8/14/2002 11:59AM ST : Created                                                            *
 *=============================================================================================*/
void ConsoleModeClass::Static_Print_Maybe(char const * string, ...)
{
	ConsoleBox.Print_Maybe("%s", string);
}



/***********************************************************************************************
 * ConsoleModeClass::cprintf -- let's get all the prints going through one place again         *
 *                                                                                             *
 *                                                                                             *
 *                                                                                             *
 * INPUT:    string                                                                            *
 *           format specifiers                                                                 *
 *                                                                                             *
 * OUTPUT:   Nothing                                                                           *
 *                                                                                             *
 * WARNINGS: None                                                                              *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   12/17/2001 5:04PM ST : Created                                                            *
 *=============================================================================================*/
void ConsoleModeClass::cprintf(char const * string, ...)
{
	if (string)	{
		char buffer[8192];

		va_list va;

		buffer[sizeof(buffer)-1] = 0;
		va_start(va, string);
		u_vsnprintf_n(buffer, sizeof(buffer)-1, string, va);
		va_end(va);

		/*
		** Have to use '%s' here or we end up doing the formatting twice.
		*/
#ifdef FREEDEDICATEDSERVER
		if (Host) {
			// Legacy progress messages end in CR to overwrite the current line.
			// The dedicated host emits complete plain lines instead.
			std::string plain;
			for (const char *ch = buffer; *ch; ++ch) {
				if (*ch == '\r' && ch[1] == '\n') continue;
				plain += *ch == '\r' ? '\n' : *ch;
			}
			Host->Write(plain);
		}
		else
#endif
			::_cprintf("%s", buffer);
		GameSideServerControlClass::Print("%s", buffer);
	}
}



/***********************************************************************************************
 * ConsoleModeClass::Get_Log_File_Nmae -- Get name of log file                                 *
 *                                                                                             *
 *                                                                                             *
 *                                                                                             *
 * INPUT:    Nothing                                                                           *
 *                                                                                             *
 * OUTPUT:   Nothing                                                                           *
 *                                                                                             *
 * WARNINGS: None                                                                              *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   8/8/2002 1:07PM ST : Created                                                              *
 *=============================================================================================*/
const char *ConsoleModeClass::Get_Log_File_Name(void)
{
	static char _log_file_name[256];
	static unsigned _last_day = UINT_MAX;

	// Generate filename for today.
	std::chrono::time_point time(std::chrono::system_clock::now());
	std::chrono::year_month_day ymd(std::chrono::floor<std::chrono::days>(time));
	sprintf(_log_file_name, "renlog_%04d-%02u-%02u.txt", static_cast<int>(ymd.year()), static_cast<unsigned>(ymd.month()), static_cast<unsigned>(ymd.day()));

	// Rotate any logs that are older than the oldest allowed.
	if (_last_day != static_cast<unsigned>(ymd.day()) && ServerSettingsClass::Get_Disk_Log_Size() != -1) {
		_last_day = static_cast<unsigned>(ymd.day());
		std::chrono::time_point oldest(time - std::chrono::hours(ServerSettingsClass::Get_Disk_Log_Size() * 24));
		std::filesystem::file_time_type oldfile;
#ifdef _LIBCPP_VERSION
		oldfile = std::chrono::file_clock::from_sys(oldest);
#else
		oldfile = std::chrono::clock_cast<std::chrono::file_clock>(oldest);
#endif
		std::regex filter("^renlog_.*\\.txt$", std::regex::icase);

		for (const auto& entry : std::filesystem::directory_iterator("./")) {
				if (entry.is_regular_file()) {
						std::string filename = entry.path().filename().string();
						if (std::regex_match(filename, filter) && entry.last_write_time() < oldfile) {
								std::filesystem::remove(entry);
						}
				}
		}
	}

	return(_log_file_name);
}



/***********************************************************************************************
 * ConsoleModeClass::Log_To_Disk -- Log console output to disk                                 *
 *                                                                                             *
 *                                                                                             *
 *                                                                                             *
 * INPUT:    String to log                                                                     *
 *                                                                                             *
 * OUTPUT:   Nothing                                                                           *
 *                                                                                             *
 * WARNINGS: None                                                                              *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   8/8/2002 12:47PM ST : Created                                                             *
 *=============================================================================================*/
void ConsoleModeClass::Log_To_Disk(const char *string)
{
	if (Host || ConsoleOutputHandle != INVALID_HANDLE_VALUE) {
		if (ServerSettingsClass::Get_Disk_Log_Size() > 0) {
   		FILE *log_file = fopen(Get_Log_File_Name(), "at");
   		if (log_file != nullptr) {
				char timestr[256] = "?";
				GetTimeFormatA(LOCALE_SYSTEM_DEFAULT, TIME_FORCE24HOURFORMAT, nullptr, "'['HH':'mm':'ss'] '", timestr, 255);
			   fwrite(timestr, 1, strlen(timestr), log_file);
			   fwrite(string, 1, strlen(string), log_file);
			   fclose(log_file);
   		}
		}
	}
}




/***********************************************************************************************
 * ConsoleModeClass::Think -- Handles input to the console box                                 *
 *                                                                                             *
 *                                                                                             *
 *                                                                                             *
 * INPUT:    Nothing                                                                           *
 *                                                                                             *
 * OUTPUT:   Nothing                                                                           *
 *                                                                                             *
 * WARNINGS: None                                                                              *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   12/17/2001 5:04PM ST : Created                                                            *
 *=============================================================================================*/
void ConsoleModeClass::Think(void)
{
#ifdef FREEDEDICATEDSERVER
	if (Host) {
		if (ShutdownDispatched) return;
		if (Host->Shutdown_Requested()) {
			ShutdownDispatched = true;
			// Use the existing quit command: it also disables automatic restart.
			ConsoleFunctionManager::Parse_Input("quit");
			return;
		}
		if (cGameData::Is_Manual_Exit()) return;
		std::vector<std::string> commands;
		Host->Poll(commands);
		for (const auto &command : commands) {
			ConsoleFunctionManager::Parse_Input(command.c_str());
			// quit/restart request exit asynchronously. Leave their restart choice
			// intact instead of executing the rest of a piped command batch.
			if (cGameData::Is_Manual_Exit()) return;
		}
	}
#endif
	static char string[256] = ">";
	int key = 0;
	static char suggestion[256] = "";
	static char last_suggestion[256] = "";
	static char help[256] = "";
	static char suggestion_stub[256];
	static unsigned int last_info_time = 0;
	static int num_players = -1;	//eh?

	static int delay = 100;

	if (ConsoleInputHandle != INVALID_HANDLE_VALUE) {

		/*
		** See if there is a key waiting in the queue.
		*/
		if (_kbhit()) {

			/*
			** Get the key from the queue.
			*/
			key = _getche();

			if (key == 0 || key == 0xE0) {
				key = _getche();
			}

			/*
			** Note the time of the last keypress.
			*/
			LastKeypressTime = TIMEGETTIME();

			switch (key) {

				/*
				** TAB key used to get command line suggestions.
				*/
				case 9:
				{
					string[Pos] = 0;
					if (!strlen(last_suggestion)) {
						strcpy(suggestion_stub, string+1);
					}
					ConsoleFunctionManager::Get_Command_Suggestion(suggestion_stub, last_suggestion, suggestion, help, 256);
					strcpy(last_suggestion, suggestion);

					/*
					** Save the cursor position.
					*/
					CONSOLE_SCREEN_BUFFER_INFO info;
					int ok = GetConsoleScreenBufferInfo(ConsoleOutputHandle, &info);

					/*
					** Clear out the two lines below.
					*/
					cprintf("\r\n                                                                               ");
					cprintf("\r\n                                                                               ");

					/*
					** Move the cursor back up one line to the current command prompt line.
					*/
					if (ok) {
						COORD new_pos = info.dwCursorPosition;
						new_pos.X = 0;
						SetConsoleCursorPosition(ConsoleOutputHandle, new_pos);
					}

					/*
					** Print the suggestion on the line below.
					*/
					cprintf("\r\n%s\r", help);

					/*
					** Move the cursor back up one line to the current command prompt line.
					*/
					if (ok) {
						COORD new_pos = info.dwCursorPosition;
						new_pos.X = 0;
						SetConsoleCursorPosition(ConsoleOutputHandle, new_pos);
					}

					/*
					** Clear out the command line and print the suggestion.
					*/
					cprintf("\r                                                                              \r>%s", suggestion);
					strcpy(string+1, suggestion);
					Pos = strlen(string);
					break;
				}

				/*
				** Handle backspace.
				*/
				case 8:
					if (Pos > 1) {
						Pos--;
						last_suggestion[0] = 0;
						cprintf(" \b");
					} else {
						/*
						** Compensate for backspace going too far.
						*/
						if (Pos == 1) {
							cprintf(">");
						}
					}
					break;

				/*
				** Handle escape.
				*/
				case 27:
					if (ProfileMode) {
						StatisticsDisplayManager::Set_Display("off");
						ProfileMode = false;
						Print("\n\n\n\n");
						Print("\n\n\n\n");
						Print("\n\n\n\n");
						Print("\n\n\n\n");
					}
					cprintf("\r                                                                              \r>");
					Pos = 1;
					string[0] = '>';
					string[1] = 0;
					break;


				/*
				** Anything else gets put into the command buffer.
				*/
				default:
					if (ProfileMode) {
						Handle_Profile_Key(key);
					} else {
						if (key == 32 || isgraph(key)) {
							string[Pos++] = char(key);
							last_suggestion[0] = 0;
						}
					}
					break;
			}

			/*
			** Handle user hitting enter (13).
			*/
			if (Pos > 1 && key == 13 || Pos > 200) {
				string[Pos] = 0;
				cprintf("\r\n                                                                              \r>");

				/*
				** Pass the command string to the console parser.
				*/
				ConsoleFunctionManager::Parse_Input(string+1);
				cprintf("\r\n>");
				Pos = 1;
				string[0] = '>';
				Apply_Attributes();
			}
		}

	}

	if (Host || ConsoleInputHandle != INVALID_HANDLE_VALUE) {
		/*
		** Preserve periodic game info, without a prompt for the dedicated host.
		*/
		delay--;
		if (delay <= 0) {
			delay = 100;
			unsigned int time = TIMEGETTIME();

			/*
			** Handle timer reset.
			*/
			if (time < last_info_time) {
				last_info_time = time;
			}

			/*
			** Print if enough time has gone by.
			*/
			if (Pos == 1 && time - LastKeypressTime > 30 * 1000) {
				if (time - last_info_time > 60 * 1000) {
					if (cNetwork::PServerConnection && cNetwork::PServerConnection->Get_Num_RHosts() != num_players) {
						num_players = cNetwork::PServerConnection->Get_Num_RHosts();
						ConsoleFunctionManager::Parse_Input("game_info");
						if (!Host) cprintf(">");
						last_info_time = time;
						Apply_Attributes();
					}
				}
			}
		}
	}
}




/***********************************************************************************************
 * ConsoleModeClass::Add_Message -- Print colored text to the console                          *
 *                                                                                             *
 *                                                                                             *
 *                                                                                             *
 * INPUT:    Formatted wide string                                                             *
 *           Color to print in                                                                 *
 *           Forced - set to true to print even if the user is currently typing at the console *
 *                                                                                             *
 * OUTPUT:   Nothing                                                                           *
 *                                                                                             *
 * WARNINGS: None                                                                              *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   12/17/2001 5:06PM ST : Created                                                            *
 *=============================================================================================*/
void ConsoleModeClass::Add_Message(WideStringClass *formatted_text, Vector3 *text_color, bool forced)
{
	if (Host) {
		if (formatted_text) {
			StringClass string(128, true);
			formatted_text->Convert_To(string);
			cprintf("%s", string.Peek_Buffer());
			Log_To_Disk(string.Peek_Buffer());
		}
		return;
	}

	if (!ProfileMode && formatted_text && text_color && (forced || (Pos == 1 && TIMEGETTIME() - LastKeypressTime > 3 * 1000))) {

		unsigned short color = 0;

		/*
		** Convert the Vector3 RGB to text attribute colors.
		*/
		if (text_color->X != 0.0f) {
			color |= FOREGROUND_RED;
			if (text_color->X > 0.4f) {
				color |= FOREGROUND_INTENSITY;
			}
		}

		if (text_color->Y != 0.0f) {
			color |= FOREGROUND_GREEN;
			if (text_color->Y > 0.4f) {
				color |= FOREGROUND_INTENSITY;
			}
		}

		if (text_color->Z != 0.0f) {
			color |= FOREGROUND_BLUE;
			if (text_color->Z > 0.4f) {
				color |= FOREGROUND_INTENSITY;
			}
		}

		if (!SlaveMaster.Am_I_Slave()) {
			SetConsoleTextAttribute(ConsoleOutputHandle, color | BACKGROUND_BLUE);
		} else {
			SetConsoleTextAttribute(ConsoleOutputHandle, color | BACKGROUND_GREEN | BACKGROUND_RED | BACKGROUND_BLUE);
		}

		StringClass string(128, true);
		formatted_text->Convert_To(string);
		cprintf("%s", string.Peek_Buffer());
		Log_To_Disk(string.Peek_Buffer());

		if (!SlaveMaster.Am_I_Slave()) {
			SetConsoleTextAttribute(ConsoleOutputHandle, MASTER_COLORS);
		} else {
			SetConsoleTextAttribute(ConsoleOutputHandle, SLAVE_COLORS);
		}

		/*
		** Reprint the prompt.
		*/
		//cprintf(">");

		Apply_Attributes();
	}
}




/***********************************************************************************************
 * ConsoleModeClass::Apply_Attributes -- Reapply the console colors.                           *
 *                                                                                             *
 *                                                                                             *
 *                                                                                             *
 * INPUT:    Nothing                                                                           *
 *                                                                                             *
 * OUTPUT:   Nothing                                                                           *
 *                                                                                             *
 * WARNINGS: None                                                                              *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   12/24/2001 1:26PM ST : Created                                                            *
 *=============================================================================================*/
void ConsoleModeClass::Apply_Attributes(void)
{
	if (Host) return;

	CONSOLE_SCREEN_BUFFER_INFO info;
	int ok = GetConsoleScreenBufferInfo(ConsoleOutputHandle, &info);

	if (ok) {
		COORD pos = info.dwCursorPosition;
		DWORD written = 0;

		if (!SlaveMaster.Am_I_Slave()) {
			FillConsoleOutputAttribute(ConsoleOutputHandle, MASTER_COLORS, 5*80, pos, &written);
		} else {
			FillConsoleOutputAttribute(ConsoleOutputHandle, SLAVE_COLORS, 5*80, pos, &written);
		}
	}
}

/***********************************************************************************************
 * ConsoleModeClass::Update_Profile -- Print the profile text                                  *
 *                                                                                             *
 *                                                                                             *
 *                                                                                             *
 * INPUT:    Profile text                                                                      *
 *                                                                                             *
 * OUTPUT:   Nothing                                                                           *
 *                                                                                             *
 * WARNINGS: None                                                                              *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   1/13/2002 12:56PM ST : Created                                                            *
 *=============================================================================================*/
void ConsoleModeClass::Set_Profile_Mode(bool set)
{
	if (Host) {
		if (set) Print("Interactive profiling display is unavailable in the dedicated console.\n");
		return;
	}
	ProfileMode = set;
	LastProfileCRC = 0;
	LastProfilePrint = 0;
}

void ConsoleModeClass::Update_Profile(StringClass profile_string)
{
	if (Host) return;

	if (profile_string.Get_Length() && ProfileMode && TIMEGETTIME() - LastProfilePrint > 1500) {

		LastProfilePrint = TIMEGETTIME();

		/*
		** Get a checksum of the profile string.
		*/
		const size_t profile_length = profile_string.Get_Length();
		WWASSERT(profile_length <= static_cast<size_t>(std::numeric_limits<unsigned long>::max()));
    unsigned int crc = CRC::Memory((unsigned char*)profile_string.Peek_Buffer(), profile_length);
		if (crc != LastProfileCRC) {


			/*
			** Create a copy of the string and scan it for '%'.
			*/
			const size_t len = profile_string.Get_Length();
			WWASSERT(len <= static_cast<size_t>(std::numeric_limits<int>::max()));
			char *str = (char*) alloca(static_cast<size_t>(len) * 2);
			char *src = profile_string.Peek_Buffer();
			char *dst = str;
			char c;

			for (size_t i=0 ; i<len ; i++) {
				c = *src++;
				/*
				** % = 37. Double up % sign so it prints literally.
				*/
				if (c == 37) {
					*dst++ = 37;
				}
				*dst++ = c;
			}
			*dst = 0;

			/*
			** Save the cursor position.
			*/
			CONSOLE_SCREEN_BUFFER_INFO info;
			int ok = GetConsoleScreenBufferInfo(ConsoleOutputHandle, &info);
			COORD pos = info.dwCursorPosition;

			/*
			** Fill the console with spaces.
			*/
			if (ok) {
				DWORD num_written = 0;
				FillConsoleOutputCharacter(ConsoleOutputHandle, ' ', 206*80, pos, &num_written);

				/*
				** Fill the attributes too, the first time.
				*/
				if (LastProfileCRC == 0) {
					if (!SlaveMaster.Am_I_Slave()) {
						FillConsoleOutputAttribute(ConsoleOutputHandle, MASTER_COLORS, 20*80, pos, &num_written);
					} else {
						FillConsoleOutputAttribute(ConsoleOutputHandle, SLAVE_COLORS, 20*80, pos, &num_written);
					}
				}
			}

			/*
			** Print out the profile info.
			*/
			Print("%s", str);

			/*
			** Move the cursor back up to the original position.
			*/
			if (ok) {
				SetConsoleCursorPosition(ConsoleOutputHandle, pos);
			}

			LastProfileCRC = crc;
		}
	}
}


/***********************************************************************************************
 * ConsoleModeClass::Handle_Profile_Key -- Handle keyboard input in profile mode               *
 *                                                                                             *
 *                                                                                             *
 *                                                                                             *
 * INPUT:    Key pressed                                                                       *
 *                                                                                             *
 * OUTPUT:   Nothing                                                                           *
 *                                                                                             *
 * WARNINGS: None                                                                              *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   1/13/2002 1:09PM ST : Created                                                             *
 *=============================================================================================*/
void ConsoleModeClass::Handle_Profile_Key(int key)
{
	if (Host) return;
	if (Get_Console()) {
		if (key >= '0' && key <= '9') {
			char profile_text[4];
			profile_text[0] = (char)key;
			profile_text[1] = 0;
			Get_Console()->Profile_Command(profile_text);
			cprintf("\r");
			LastProfilePrint = 0;
		} else {
			if (key >= 'a' && key <= 'z') {
				char profile_text[4];
				profile_text[0] = '1';
				profile_text[1] = (char)(key - 'a') + '0';
				profile_text[2] = 0;
				Get_Console()->Profile_Command(profile_text);
				cprintf("\r");
				LastProfilePrint = 0;
			} else {
				if (key == '.') {
					Get_Console()->Profile_Command("up");
					cprintf("\r");
					LastProfilePrint = 0;
				}
			}
		}
	}
}




/***********************************************************************************************
 * ConsoleModeClass::Wait_For_Keypress -- Wait for user to press a key                         *
 *                                                                                             *
 *                                                                                             *
 *                                                                                             *
 * INPUT:    Nothing                                                                           *
 *                                                                                             *
 * OUTPUT:   Nothing                                                                           *
 *                                                                                             *
 * WARNINGS: None                                                                              *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   2/4/2002 11:10AM ST : Created                                                             *
 *=============================================================================================*/
void ConsoleModeClass::Wait_For_Keypress(void)
{
	if (Get_Console()) {
		if (ConsoleInputHandle != INVALID_HANDLE_VALUE) {
			Print("** Press any key to continue **\n");
		}
		_getch();
	}
}
