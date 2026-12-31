#pragma once
#include <QWidget>
QWidget *createSearch(QWidget *overlay, const QString &query);
QWidget *createDashboard(QWidget *overlay);
QWidget *createStack(QWidget *overlay, QString name);
