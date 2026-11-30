QT += widgets
CONFIG += c++17
TEMPLATE = app
TARGET = coursework-qt
RC_ICONS = app.ico

app_resources.files = app.ico special_offer.html
app_resources.prefix = /
RESOURCES += app_resources

SOURCES += qt_main.cpp mainwindow.cpp \
           Client.cpp Date.cpp ClientDatabase.cpp ClientFile.cpp \
           clientdialog.cpp

HEADERS += mainwindow.h Client.h Date.h \
           ClientDatabase.h ClientFile.h Vector.h \
           clientdialog.h

FORMS += mainwindow.ui \
    clientdialog.ui

DEFINES += $$shell_quote(COURSEWORK_PROJECT_DIR=\"$$PWD\")
