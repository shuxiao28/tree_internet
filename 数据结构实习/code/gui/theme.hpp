#pragma once

class QApplication;

// 统一使用浅色界面，避免系统深色主题导致自定义绘制区域与控件配色不一致。
void applyApplicationTheme(QApplication& application);
