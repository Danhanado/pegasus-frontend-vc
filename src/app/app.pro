TARGET = pegasus-fe
CONFIG += c++11 warn_on exceptions_off rtti_off

SOURCES += main.cpp
DEFINES *= $${COMMON_DEFINES}

RESOURCES += "$${TOP_SRCDIR}/assets/assets.qrc"
OTHER_FILES += qmlplugins.qml


# Linking

include($${TOP_SRCDIR}/src/link_to_backend.pri)
include($${TOP_SRCDIR}/src/link_to_frontend.pri)


# Translations

EXTRA_TRANSLATIONS = $$files($${TOP_SRCDIR}/lang/pegasus_*.ts)
CONFIG += lrelease embed_translations


# Deployment

include(install.pri)
android: include(C:/Users/Danhanado/AppData/Local/Android/Sdk/android_openssl/openssl.pri)
