QT += core gui widgets

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = opencvtest
TEMPLATE = app

DEFINES += QT_DEPRECATED_WARNINGS

SOURCES += main.cpp \
           mainwindow.cpp

HEADERS += mainwindow.h

FORMS += mainwindow.ui

# -------------------------------------------------
# OPENCV PATH (prilagodi ako je drugačije kod tebe)
# -------------------------------------------------
OPENCV_DIR = C:/opencv/build

INCLUDEPATH += $$OPENCV_DIR/install/include

# -------------------------------------------------
# LIB PATH
# -------------------------------------------------
LIBS += -L$$OPENCV_DIR/lib

# -------------------------------------------------
# OpenCV 4.12 (MinGW import libs)
# -------------------------------------------------
LIBS += -lopencv_core4120
LIBS += -lopencv_imgproc4120
LIBS += -lopencv_highgui4120
LIBS += -lopencv_imgcodecs4120
LIBS += -lopencv_features2d4120
LIBS += -lopencv_calib3d4120

# -------------------------------------------------
# Windows system libs (ponekad potrebni za GUI/OpenCV)
# -------------------------------------------------
LIBS += -luser32 -lgdi32 -lole32