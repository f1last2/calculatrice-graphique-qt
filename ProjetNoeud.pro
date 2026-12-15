# J'ajoute le module widgets de Qt (QWidget, QLineEdit, QPushButton, QPainter...)
QT += widgets

# J'utilise C++17 pour disposer des fonctions mathématiques standards (std::isfinite, std::isnan...)
CONFIG += c++17

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

# Je liste tous les fichiers sources à compiler (j'inclus graphwidget.cpp avec les autres)
SOURCES += \
    graphwidget.cpp \
    main.cpp \
    node.cpp \
    parser.cpp \
    widget.cpp

# Je liste tous les fichiers d'en-tête (qmake lance moc sur ceux qui contiennent Q_OBJECT)
HEADERS += \
    graphwidget.h \
    node.h \
    parser.h \
    widget.h

# Je déclare le fichier d'interface : uic génère ui_widget.h à partir de widget.ui
FORMS += \
    widget.ui

# Default rules for deployment.
# Je garde les règles d'installation générées par Qt Creator
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
