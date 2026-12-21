pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as QQC2
import QtQuick.Dialogs

import org.kde.kirigami as Kirigami

// TODO: split all this into different files good God
Window {
    id: root

    property string highlightedClass: ""

    minimumWidth: 800
    minimumHeight: 400
    width: 1000
    height: 600

    title: {
        var titleStr = "Qmsstyles Tool - ";
        if (backend.loaded) {
            titleStr += backend.currentStyleName + " (" + backend.currentStyleStandard + ")";
        } else {
            titleStr += "No visual style loaded";
        }
    }

    color: "#f4f4f6"

    visible: true

    QmsstylesBackend {
        id: backend
        objectName: "backend"     // for access from C++
        imageFileItem: imageFileItem
        currentElement: treeView.selectionModel.currentIndex
    }

    // TODO: only load these when needed
    FileDialog {
        id: openDialog

        nameFilters: [ "Windows Visual Style (*.msstyles)" ]
        acceptLabel: "Open"
        onAccepted: {
            backend.load(selectedFile);
        }
    }

    FileDialog {
        id: extractDialog

        fileMode: FileDialog.SaveFile
        nameFilters: [ "Image files (*.png *.bmp)" ]
        acceptLabel: "Extract"
        defaultSuffix: backend.currentStyleStandard <= 6 ? ".bmp" : ".png"
        currentFile: imageFileItem.name
        onAccepted: {
            imageFileItem.extractTo(selectedFile);
        }
    }

    FileDialog {
        id: dumpDialog

        fileMode: FileDialog.SaveFile
        nameFilters: [ "Text files (*.txt)" ]
        acceptLabel: "Dump"
        defaultSuffix: ".txt"
        currentFile: backend.currentStyleName + " CMAP"
        onAccepted: {
            backend.dumpCMAP(selectedFile);
        }
    }

    ColumnLayout {
        anchors.fill: parent

        spacing: 0

        Item {
            Layout.fillWidth: true
            Layout.minimumHeight: 32

            BorderImage {
                anchors.fill: parent

                border {
                    left: 1
                    right: 1
                    top: 1
                    bottom: 1
                }
                source: "qrc:/res/commandbar.png"
            }

            RowLayout {
                component CommandButton: MouseArea {
                    id: controlRoot

                    property alias text: lbl.text
                    property alias icon: icon.source

                    implicitWidth: contentRow.implicitWidth + 14
                    implicitHeight: 24

                    hoverEnabled: true

                    Item {
                        id: contents

                        anchors.fill: parent

                        BorderImage {
                            anchors.fill: parent

                            border {
                                top: 3
                                bottom: 3
                                right: 3
                                left: 3
                            }

                            source: "qrc:/res/cmdbtn" + (!controlRoot.pressed ? "-hover" : "-pressed") + ".png"

                            visible: controlRoot.containsMouse || controlRoot.pressed
                        }

                        RowLayout {
                            id: contentRow

                            anchors.fill: parent
                            anchors.rightMargin: 6
                            anchors.leftMargin: 6

                            spacing: 2

                            Kirigami.Icon {
                                id: icon

                                implicitWidth: 16
                                implicitHeight: implicitWidth

                                opacity: controlRoot.enabled ? 1.0 : 0.5
                            }

                            Text {
                                id: lbl

                                color: "white"

                                visible: text !== ""
                                opacity: controlRoot.enabled ? 1.0 : 0.5
                            }
                        }
                    }
                }

                anchors.fill: parent
                anchors.leftMargin: 3
                anchors.rightMargin: 3

                spacing: 4

                CommandButton {
                    icon: "document-open"
                    text: "Open"
                    onClicked: openDialog.open();
                }

                CommandButton {
                    icon: "insert-image"
                    text: "Extract image"
                    enabled: imageFileItem.imageFiles.length != 0
                    onClicked: extractDialog.open();
                }

                CommandButton {
                    icon: "filter"
                    text: "Dump CMAP"
                    enabled: backend.loaded
                    onClicked: dumpDialog.open();
                }

                Item { Layout.fillWidth: true }
            }
        }

        RowLayout {
            id: mainContents

            component Separator: Item {
                property Item resizeTarget: parent

                implicitWidth: 2
                implicitHeight: parent.height

                Rectangle {
                    width: 1
                    height: parent.height
                    color: "#a7bac5"
                }

                Rectangle {
                    x: 1
                    width: 1
                    height: parent.height
                    color: "#fafafa"
                }
            }

            component Header: BorderImage {
                property alias text: lbl.text

                anchors {
                    left: parent.left
                    right: parent.right
                    top: parent.top
                }

                height: 24

                border {
                    left: 2
                    right: 2
                    top: 0
                    bottom: 2
                }
                source: "qrc:/res/header.png"

                Text {
                    id: lbl

                    anchors.fill: parent

                    verticalAlignment: Text.AlignVCenter
                    leftPadding: 6
                    elide: Text.ElideRight
                }
            }

            spacing: 0

            Layout.fillWidth: true
            Layout.fillHeight: true

            Rectangle {
                id: structureContainer

                Layout.preferredWidth: 300
                Layout.fillHeight: true

                Header { text: "Class Tree" }

                ColumnLayout {
                    anchors.fill: parent
                    anchors.topMargin: 24
                    anchors.rightMargin: 2

                    spacing: 0

                    QQC2.TextField {
                        id: clsSearch

                        Layout.fillWidth: true
                        Layout.preferredHeight: 23

                        leftPadding: 7
                        rightPadding: 2
                        topPadding: 2
                        bottomPadding: 2

                        placeholderText: "Search class..."
                        color: "black"
                        font.italic: !activeFocus
                        enabled: backend.loaded
                        onTextChanged: {
                            if (text == "") {
                                backend.structureModel.currentSearch = clsSearch.text;
                            } else {
                                searchDelay.restart();
                            }
                        }

                        Timer {
                            id: searchDelay
                            interval: 500
                            onTriggered: backend.structureModel.currentSearch = clsSearch.text;
                        }
                    }

                    Text {
                        Layout.topMargin: 4

                        Layout.alignment: Qt.AlignCenter

                        text: "(empty)"
                        font.italic: true

                        opacity: 0.5
                        visible: backend.structureModel.count == 0
                    }

                    QQC2.ScrollView {
                        Layout.fillWidth: true
                        Layout.fillHeight: true

                        contentWidth: treeView.contentWidth
                        contentHeight: treeView.contentHeight

                        TreeView {
                            id: treeView

                            width: parent.width

                            clip: true
                            alternatingRows: false
                            interactive: false
                            selectionModel: ItemSelectionModel {
                                onCurrentIndexChanged: {
                                    // https://doc.qt.io/qt-6/qmodelindex-and-related-classes-in-qml.html
                                    var index = currentIndex;
                                    while (index.parent.valid) {
                                        index = index.parent;
                                    }

                                    var className = index.data(1);
                                    var baseClassName = index.data(2);

                                    inheritsText.text = className + " ";
                                    if (baseClassName == "") {
                                        inheritsText.text += "does not inherit from any class";
                                        root.highlightedClass = "";
                                    } else {
                                        inheritsText.text += "inherits from " + baseClassName;
                                        root.highlightedClass = baseClassName;
                                    }
                                }
                            }
                            model: backend.structureModel
                            reuseItems: false
                            delegate: QQC2.TreeViewDelegate {
                                id: controlRoot

                                implicitWidth: treeView.width
                                implicitHeight: 18

                                leftMargin: 0

                                verticalPadding: 0

                                // HACK: manage the indicator clicking ourselves because it breaks when overriding
                                //       the default contentItem for whatever reason
                                MouseArea {
                                    anchors {
                                        left: parent.left
                                        leftMargin: controlRoot.indentation * controlRoot.depth
                                        top: parent.top
                                        bottom: parent.bottom
                                    }

                                    width: controlRoot.indentation

                                    onClicked: {
                                        if (controlRoot.expanded) {
                                            treeView.collapseRecursively(controlRoot.row, controlRoot.depth + 1);
                                        } else {
                                            treeView.expandRecursively(controlRoot.row, controlRoot.depth + 1);
                                        }
                                    }
                                }

                                contentItem: RowLayout {
                                    id: row

                                    property alias truncated: display.truncated

                                    spacing: 4

                                    QQC2.Label {
                                        id: display

                                        // __contentIndent is org.kde.desktop QQC2 style only
                                        Layout.maximumWidth: controlRoot.width - controlRoot.__contentIndent -
                                                             classId.implicitWidth - row.spacing
                                        Layout.preferredHeight: 16

                                        text: model.display
                                        elide: Text.ElideRight
                                        color: root.highlightedClass == text ? "blue" : "black"
                                    }

                                    QQC2.Label {
                                        id: classId

                                        Layout.preferredHeight: 16

                                        text: "(ID: " + model.id + ")"
                                        font.italic: true
                                        color: "black"

                                        opacity: 0.5
                                    }

                                    Item { Layout.fillWidth: true }
                                }
                            }
                        }
                    }
                }

                Separator { anchors.right: parent.right }
            }

            Item {
                id: previewContainer

                Layout.fillWidth: true
                Layout.fillHeight: true

                Header { text: "Image Preview" }

                ColumnLayout {
                    anchors.fill: parent
                    anchors.topMargin: 24

                    spacing: 0

                    QQC2.TabBar {
                        id: tabBar

                        Layout.fillWidth: true
                        Layout.preferredHeight: 23

                        currentIndex: imageFileItem.currentIndex
                        onCurrentIndexChanged: imageFileItem.currentIndex = Math.min(0, currentIndex);

                        Repeater {
                            model: imageFileItem.imageFiles.length > 1 ? imageFileItem.imageFiles.length : 0
                            delegate: QQC2.TabButton {
                                required property var model

                                width: contentItem.implicitWidth + 16
                                height: 21

                                topPadding: 2
                                bottomPadding: 4

                                contentItem: Text { // forced to do this in order to have small padding
                                    text: imageFileItem.imageFiles[model.index]

                                    verticalAlignment: Text.AlignVCenter
                                    horizontalAlignment: Text.AlignHCenter
                                }
                            }
                        }
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 1

                        color: "gray"
                    }

                    QQC2.ScrollView {
                        id: imageScrollView

                        Layout.fillWidth: true
                        Layout.fillHeight: true

                        contentWidth: imageFileContainer.implicitWidth
                        contentHeight: imageFileContainer.implicitHeight

                        Item {
                            id: imageFileContainer

                            implicitWidth: Math.max(imageFileItem.implicitWidth, imageScrollView.width)
                            implicitHeight: Math.max(imageFileItem.implicitHeight, imageScrollView.height)

                            Image {
                                anchors.fill: parent

                                source: "qrc:/res/transparentboxesthing.png"
                                fillMode: Image.Tile
                            }

                            ImageFileItem {
                                id: imageFileItem
                                anchors.centerIn: parent
                            }
                        }
                    }
                }
            }

            Rectangle {
                id: propertiesContainer

                Layout.preferredWidth: 250
                Layout.fillHeight: true

                Item {
                    anchors.fill: parent
                    anchors.leftMargin: 2

                    QQC2.HorizontalHeaderView {
                        id: headers

                        height: 24

                        interactive: false
                        clip: true
                        syncView: tableView
                        textRole: "name" // to silence the warning
                        delegate: Item {
                            required property var model

                            implicitWidth: headers.width / 2
                            implicitHeight: 24

                            // TODO FIXME: this should be loaded on the first header only
                            Header {
                                parent: headers
                                z: -1
                            }

                            Header {
                                anchors.leftMargin: model.index > 0 ? -tableView.columnSpacing : 0
                                anchors.rightMargin: model.index < headers.count - 1 ? -tableView.columnSpacing : 0

                                text: model.name
                            }
                        }
                    }

                    Separator {
                        id: headerSeparator

                        anchors.top: headers.bottom

                        x: headers.columnWidth(tableView.leftColumn)
                        Connections {
                            target: tableView

                            function onLayoutChanged() {
                                headerSeparator.x = Qt.binding(() => headers.columnWidth(tableView.leftColumn) - tableView.contentX);
                            }
                        }

                        opacity: 0.5
                    }

                    Text {
                        anchors.top: headers.bottom
                        anchors.topMargin: 4

                        anchors.horizontalCenter: parent.horizontalCenter

                        text: "(empty)"
                        font.italic: true

                        opacity: 0.5
                        visible: backend.propertiesModel.count == 0
                    }

                    TableView {
                        id: tableView

                        anchors {
                            left: parent.left
                            right: parent.right
                            top: headers.bottom
                            bottom: parent.bottom
                        }

                        QQC2.ScrollBar.horizontal: QQC2.ScrollBar {  }
                        QQC2.ScrollBar.vertical: QQC2.ScrollBar {  }

                        resizableColumns: true
                        alternatingRows: false
                        model: backend.propertiesModel
                        interactive: false
                        clip: true
                        reuseItems: false
                        selectionMode: TableView.SingleSelection
                        editTriggers: TableView.DoubleTapped
                        columnSpacing: 2
                        delegate: QQC2.TableViewDelegate {
                            id: delegateRoot

                            // the KDE desktop QQC2 sets some nasty defaults
                            leftPadding: 0
                            rightPadding: 0
                            topPadding: 0
                            bottomPadding: 0

                            leftInset: 0
                            rightInset: 0
                            topInset: 0
                            bottomInset: 0

                            background: Item {  }

                            contentItem: Text {
                                leftPadding: 2
                                rightPadding: 2
                                topPadding: 1
                                bottomPadding: 1

                                text: delegateRoot.model.name ?? ""
                                elide: Text.ElideRight
                            }

                            TableView.editDelegate: QQC2.TextField {
                                width: delegateRoot.width
                                height: delegateRoot.height

                                leftPadding: 2
                                rightPadding: 2
                                topPadding: 1
                                bottomPadding: 1

                                // TODO: make the model pass the validator
                                /*validator: RegularExpressionValidator {
                                 * // longest regex i've done in my entire life
                                 *               regularExpression: /(?:(?:\d{1,}(?:(?:(?:\, )|(?:\,))))|\d{1,}$){4,4}/
                            }*/
                                color: acceptableInput ? "black" : "red"
                                text: delegateRoot.model.name ?? ""

                                QQC2.ToolTip.visible: delegateRoot.hovered
                                QQC2.ToolTip.text: delegateRoot.model.formatHelp

                                TableView.onCommit: delegateRoot.model.name = text
                            }
                        }
                    }
                }

                Separator { anchors.left: parent.left }
            }
        }

        Item {
            id: statusBar

            Layout.fillWidth: true
            Layout.preferredHeight: 24

            function showMessage(message: string) {
                statusText.text = message;
                messageDelay.restart();
            }

            Timer {
                id: messageDelay
                interval: 3000
                onTriggered: statusText.text = "";
            }

            BorderImage {
                anchors.fill: parent
                border {
                    left: 1
                    right: 1
                    top: 2
                    bottom: 1
                }
                source: "qrc:/res/statusbar.png"
            }

            RowLayout {
                component SBSeparator: Item {
                    Layout.topMargin: 2
                    Layout.bottomMargin: 1
                    Layout.minimumWidth: 1
                    Layout.maximumWidth: 1
                    Layout.fillHeight: true

                    Rectangle {
                        anchors.fill: parent
                        color: "#d7d7d7"
                    }
                }

                anchors {
                    fill: parent
                    leftMargin: 3
                    rightMargin: 3
                }

                spacing: 6

                Text {
                    Layout.alignment: Qt.AlignVCenter
                    text: backend.structureModel.count + " classes"
                }
                SBSeparator {  }
                Text {
                    id: inheritsText
                    Layout.alignment: Qt.AlignVCenter
                }
                SBSeparator {  }
                Text {
                    id: statusText
                    Layout.alignment: Qt.AlignVCenter
                }
                SBSeparator {  }

                Item { Layout.fillWidth: true }

                SBSeparator {  }
                Text {
                    id: versionText
                    Layout.alignment: Qt.AlignVCenter
                    text: backend.loaded ? backend.currentStylePath : ""
                }
            }
        }
    }
}
