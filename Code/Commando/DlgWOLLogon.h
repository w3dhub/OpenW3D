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

/******************************************************************************
*
* FILE
*     $Archive: /Commando/Code/Commando/DlgWOLLogon.h $
*
* DESCRIPTION
*     Quick match dialog
*
* PROGRAMMER
*     Denzil E. Long, Jr.
*     $Author: Denzil_l $
*
* VERSION INFO
*     $Revision: 14 $
*     $Modtime: 1/18/02 11:44p $
*
******************************************************************************/

#ifndef __DLGWOLLOGON_H__
#define __DLGWOLLOGON_H__

#include "DlgWOLWait.h"
#include <wwui/popupdialog.h>
#include <wwlib/Notify.h>
#include <WWOnline/RefPtr.h>

class DlgWOLLogon;

class DlgWOLLogonEvent :
		public TypedEvent<DlgWOLLogonEvent, DlgWOLLogon>
	{
	public:
		enum Event {Cancel = 0, Login};

		Event GetEvent(void) const
			{return mEvent;}

		DlgWOLLogonEvent(Event event, DlgWOLLogon& dialog) :
				TypedEvent<DlgWOLLogonEvent, DlgWOLLogon>(dialog),
				mEvent(event)
			{}

		~DlgWOLLogonEvent()
			{}

	private:
		Event mEvent;
	};


class DlgWOLLogon :
		public PopupDialogClass,
		public Notifier<DlgWOLLogonEvent>
	{
	public:
		static bool DoDialog(const unichar_t* login, Observer<DlgWOLLogonEvent>* observer);

		void GetLogin(const unichar_t** login, const unichar_t** password, bool& encrypted);
		bool IsRememberLoginChecked(void);

	protected:
		DlgWOLLogon();
		virtual ~DlgWOLLogon();

		bool FinalizeCreate(const unichar_t* login);

		void On_Init_Dialog(void) override;
		void On_Command(int ctrl, int message, unsigned int param) override;

		void UpdatePersonas(void);
		void SelectPersona(const unichar_t* name);
		void AutoComplete(const unichar_t* name);

		// Notifications
		void On_ComboBoxCtrl_Sel_Change(ComboBoxCtrlClass* combo, int id, int oldsel, int newsel) override;
		void On_ComboBoxCtrl_Edit_Change(ComboBoxCtrlClass* combo, int id) override;
		void On_EditCtrl_Change(EditCtrlClass* edit, int id) override;
		void On_EditCtrl_Enter_Pressed(EditCtrlClass* edit, int id) override;

		DECLARE_NOTIFIER(DlgWOLLogonEvent)

	private:
		DlgWOLLogon(const DlgWOLLogon&);
		const DlgWOLLogon& operator=(const DlgWOLLogon&);

		WideStringClass mLogin;
		bool mIsPasswordEncrypted;
		};

#endif // __DLGWOLLOGON_H__
