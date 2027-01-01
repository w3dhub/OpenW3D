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

class W3DViewport;

namespace Ui {
class AnimationSettingsDialog;
}

class AnimationSettingsDialog final : public QDialog
{
    Q_OBJECT

public:
    explicit AnimationSettingsDialog(W3DViewport &viewport, QWidget *parent = nullptr);
    ~AnimationSettingsDialog() override;

private:
    void updateSpeed(int percent);

    Ui::AnimationSettingsDialog *_ui = nullptr;
    W3DViewport *_viewport = nullptr;
};
