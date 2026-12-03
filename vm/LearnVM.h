#pragma once

#include "services/AtlasLibrary.h"
#include "services/CycleService.h"

#include <QObject>
#include <QVariantList>

namespace cadence {

/// Learn: "For you" mapped onto her cycle day, the atlas's sections, the
/// glossary and the sources (UC-05, UC-06). Reads only the atlas bundle.
class LearnVM : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool forYouShown READ forYouShown NOTIFY changed)
    Q_PROPERTY(QString phaseLabel READ phaseLabel NOTIFY changed)
    Q_PROPERTY(QString dayNote READ dayNote NOTIFY changed)
    Q_PROPERTY(QString phaseBody READ phaseBody NOTIFY changed)
    Q_PROPERTY(QString phaseMind READ phaseMind NOTIFY changed)
    Q_PROPERTY(QString modelNote READ modelNote NOTIFY changed)
    Q_PROPERTY(QVariantList dayFacts READ dayFacts NOTIFY changed)
    Q_PROPERTY(QVariantList sections READ sections CONSTANT)
    Q_PROPERTY(QString query READ query WRITE setQuery NOTIFY queryChanged)
    Q_PROPERTY(QVariantList glossary READ glossary NOTIFY queryChanged)
    Q_PROPERTY(QString sources READ sources CONSTANT)

public:
    LearnVM(CycleService *service, const AtlasLibrary *atlas, QObject *parent = nullptr);

    bool forYouShown() const;
    QString phaseLabel() const;
    QString dayNote() const;
    QString phaseBody() const;
    QString phaseMind() const;
    QString modelNote() const;
    /// {label, value, badge}: every number carries its provenance badge.
    QVariantList dayFacts() const;
    QVariantList sections() const;
    QString query() const { return m_query; }
    void setQuery(const QString &query);
    QVariantList glossary() const;
    QString sources() const;

    Q_INVOKABLE QVariantList sectionRows(const QString &id) const;
    /// The definition behind a tappable term; empty when unknown.
    Q_INVOKABLE QString define(const QString &term) const;

signals:
    void changed();
    void queryChanged();

private:
    QJsonObject today() const;

    CycleService *m_service;
    const AtlasLibrary *m_atlas;
    QString m_query;
};

} // namespace cadence
