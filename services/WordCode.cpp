#include "WordCode.h"

#include "Crypto.h"

#include <QCryptographicHash>
#include <QFile>

#include <algorithm>

namespace cadence {

namespace {

constexpr int kSecretBytes = 32;
constexpr int kWords = 24;
constexpr int kBitsPerWord = 11;

/// The bits of `bytes`, most significant first, `count` at a time.
int bitsAt(const QByteArray &bytes, int firstBit, int count)
{
    int value = 0;
    for (int i = 0; i < count; ++i) {
        const int bit = firstBit + i;
        const int byte = static_cast<unsigned char>(bytes[bit / 8]);
        value = (value << 1) | ((byte >> (7 - bit % 8)) & 1);
    }
    return value;
}

/// BIP-39: the secret followed by the first byte of its SHA-256.
QByteArray withChecksum(const QByteArray &secret)
{
    return secret + QCryptographicHash::hash(secret, QCryptographicHash::Sha256).left(1);
}

} // namespace

WordCode::WordCode(const QString &listPath)
{
    QFile file(listPath);
    if (!file.open(QIODevice::ReadOnly))
        return;
    const QList<QByteArray> lines = file.readAll().split('\n');
    for (const QByteArray &line : lines) {
        const QByteArray word = line.trimmed();
        if (!word.isEmpty())
            m_words.append(QString::fromLatin1(word));
    }
}

QStringList WordCode::toWords(const QByteArray &secret) const
{
    QStringList out;
    if (!isReady() || secret.size() != kSecretBytes)
        return out;
    const QByteArray bits = withChecksum(secret);
    for (int i = 0; i < kWords; ++i)
        out.append(m_words.at(bitsAt(bits, i * kBitsPerWord, kBitsPerWord)));
    return out;
}

std::optional<QByteArray> WordCode::fromWords(const QString &typed) const
{
    if (!isReady())
        return std::nullopt;
    const QStringList words = typed.toLower().simplified().split(QLatin1Char(' '), Qt::SkipEmptyParts);
    if (words.size() != kWords)
        return std::nullopt;
    QByteArray bits(kSecretBytes + 1, '\0');
    for (int i = 0; i < kWords; ++i) {
        // The list is sorted, so a word is found by halving.
        const auto it = std::lower_bound(m_words.begin(), m_words.end(), words[i]);
        if (it == m_words.end() || *it != words[i])
            return std::nullopt;
        const int index = static_cast<int>(it - m_words.begin());
        for (int b = 0; b < kBitsPerWord; ++b) {
            if ((index >> (kBitsPerWord - 1 - b)) & 1) {
                const int bit = i * kBitsPerWord + b;
                bits[bit / 8] = static_cast<char>(bits[bit / 8] | (1 << (7 - bit % 8)));
            }
        }
    }
    const QByteArray secret = bits.left(kSecretBytes);
    if (withChecksum(secret) != bits)
        return std::nullopt;
    return secret;
}

QString WordCode::inviteCode() const
{
    QStringList out;
    if (!isReady())
        return QString();
    const QByteArray random = Crypto::randomBytes(9); // 72 bits; 66 are used
    for (int i = 0; i < 6; ++i)
        out.append(m_words.at(bitsAt(random, i * kBitsPerWord, kBitsPerWord)));
    return out.join(QLatin1Char(' '));
}

QStringList WordCode::fingerprint(const QByteArray &publicKeyA, const QByteArray &publicKeyB) const
{
    QStringList out;
    if (!isReady() || publicKeyA.isEmpty() || publicKeyB.isEmpty())
        return out;
    // Sorted, so both sides hash the same bytes whichever key is "mine".
    const QByteArray digest = publicKeyA < publicKeyB
        ? Crypto::hash("cadence-fingerprint-v1" + publicKeyA + publicKeyB)
        : Crypto::hash("cadence-fingerprint-v1" + publicKeyB + publicKeyA);
    for (int i = 0; i < 6; ++i)
        out.append(m_words.at(bitsAt(digest, i * kBitsPerWord, kBitsPerWord)));
    return out;
}

} // namespace cadence
