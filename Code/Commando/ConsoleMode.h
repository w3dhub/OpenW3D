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
 *                     $Archive:: /Commando/Code/Commando/ConsoleMode.h                       $*
 *                                                                                             *
 *                      $Author:: Steve_t                                                     $*
 *                                                                                             *
 *                     $Modtime:: 8/14/02 12:00p                                              $*
 *                                                                                             *
 *                    $Revision:: 10                                                          $*
 *                                                                                             *
 *---------------------------------------------------------------------------------------------*
 * Functions:                                                                                  *
 * - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */


#include <win.h>
#include "wwformat.h"
#include <cstddef>

class WideStringClass;
class StringClass;
class Vector3;
namespace OpenW3D { class ConsoleHost; }

/*
** This is a console interface for the game so you can do stuff even if you can't display the main game window.
**
**
*/
class ConsoleModeClass
{
	public:
		/*
		** Constructor, destructor.
		*/
		ConsoleModeClass(void);
		~ConsoleModeClass(void);

		/*
		** Init.
		*/
		void Init(void);
		// The dedicated main owns this host; the client keeps its legacy console.
		void Set_Host(OpenW3D::ConsoleHost *host) { Host = host; ShutdownDispatched = false; }
		void Set_Title(char *name, char *settings);

		/*
		** Input processing.
		*/
		void Think();
		void Wait_For_Keypress(void);

		/*
		** Console output.
		*/
		void Print(char const * string, ...) OPENW3D_PRINTF_VARARG_FUNC(2);
		void Print_Maybe(char const * string, ...) OPENW3D_PRINTF_VARARG_FUNC(2);
		static void Static_Print_Maybe(char const * string, ...) OPENW3D_PRINTF_VARARG_FUNC(1);
		void Add_Message(WideStringClass *formatted_text, Vector3 *text_color, bool forced = false);

		/*
		** Profiling support.
		*/
		void Update_Profile(StringClass profile_string);
		void Set_Profile_Mode(bool set);
		void Handle_Profile_Key(int key);

		/*
		** Master/Slave console window settings/support.
		*/
		void Set_Exclusive(bool set) {IsExclusive = set;}
		bool Is_Exclusive(void) {return(IsExclusive);}
		HWND Get_Slave_Window_By_Title(char *name, char *settings);
		StringClass Compose_Window_Title(char *name, char *settings, bool slave);
		void cprintf(char const * string, ...) OPENW3D_PRINTF_VARARG_FUNC(2);

		/*
		** File logging.
		*/
		void Log_To_Disk(const char *string);
		const char *Get_Log_File_Name(void);

	private:
		OpenW3D::ConsoleHost *Host = nullptr;
		bool ShutdownDispatched = false;
		/*
		** Private functions.
		*/
		void Apply_Attributes(void);

		/*
		** Input and output handles.
		*/
		HANDLE	ConsoleInputHandle;
		HANDLE	ConsoleOutputHandle;

		/*
		** Window handle.
		*/
		HWND		ConsoleWindow;

		/*
		** Input parsing variables.
		*/
		unsigned int LastKeypressTime;
		size_t		Pos;

		/*
		** Console title bar contents.
		*/
		char		Title[256];

		/*
		** Is console mode the only mode?
		*/
		bool		IsExclusive;

		/*
		** Is the console in profile mode?
		*/
		bool		ProfileMode;

		/*
		** Last profile text CRC.
		*/
		unsigned int LastProfileCRC;

		/*
		** Last time we printed the profile.
		*/
		unsigned int LastProfilePrint;

};

/*
** Single instance of console.
*/
extern ConsoleModeClass ConsoleBox;
