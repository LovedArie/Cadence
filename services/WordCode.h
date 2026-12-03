#pragma once

#include <QByteArray>
#include <QString>
#include <QStringList>

#include <optional>

namespace cadence {

/// Bytes as words she can write down (ADR-005: the 24-word recovery
/// code; ADR-006: the 6-word fingerprint). The word list and the coding
/// are BIP-39's English list: 2048 words, 11 bits each, with a checksum
/// that catches a mistyped or swapped word.
class WordCode {
public:
    /// The bundled list by default; a file path in tests.
    explicit WordCode(const QString &listPath = QStringLiteral(":/words/bip39-english.txt"));

    /// False when the list is missing or is not the expected 2048 words.
    bool isReady() const { return m_words.size() == 2048; }

    /// 32 bytes → 24 words. Empty when `secret` is not 32 bytes.
    QStringList toWords(const QByteArray &secret) const;
    /// 24 words → 32 bytes. Case and extra spaces are forgiven; an
    /// unknown word or a failed checksum is not.
    std::optional<QByteArray> fromWords(const QString &typed) const;

    /// A fresh invite code: six random words (66 bits).
    QString inviteCode() const;

    /// Six words that are the same on both phones only when both hold the
    /// same two public keys, whoever computes them.
    QStringList fingerprint(const QByteArray &publicKeyA, const QByteArray &publicKeyB) const;

private:
    QStringList m_words;
};

} // namespace cadence
