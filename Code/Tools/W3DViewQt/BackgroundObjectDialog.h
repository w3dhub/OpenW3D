/*
** Copyright 2025-2027 OpenW3D Contributors
**
** This program is free software: you can redistribute it and/or modify
** it under the terms of the GNU General Public License as published by
** the Free Software Foundation, either version 3 of the License, or
** (at your option) any later version.
** This program is distributed WITHOUT ANY WARRANTY; without even the
** implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
** See the GNU General Public License for more details.
** You should have received a copy of the GNU General Public License
** along with this program. If not, see <https://www.gnu.org/licenses/>.
*/

#pragma once

#include <QDialog>
#include <QString>

namespace Ui {
class BackgroundObjectDialog;
}

class BackgroundObjectDialog final : public QDialog
{
    Q_OBJECT

public:
    explicit BackgroundObjectDialog(const QString &currentName, QWidget *parent = nullptr);
    ~BackgroundObjectDialog() override;

    QString selectedName() const;

private slots:
    void onSelectionChanged();
    void onClear();

private:
    Ui::BackgroundObjectDialog *_ui = nullptr;
};
