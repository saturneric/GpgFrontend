<?xml version="1.0" encoding="utf-8"?>
<!DOCTYPE TS>
<TS version="2.1" language="zh_TW">
<context>
    <name>GpgFrontend</name>
    <message>
        <location filename="../../../../src/core/utils/GpgUtils.cpp" line="1579"/>
        <source>OK</source>
        <translation>確定</translation>
    </message>
    <message>
        <location filename="../../../../src/core/utils/GpgUtils.cpp" line="1581"/>
        <source>Expiring Soon</source>
        <translation>即將到期</translation>
    </message>
    <message>
        <location filename="../../../../src/core/utils/GpgUtils.cpp" line="1583"/>
        <source>Expired</source>
        <translation>已過期</translation>
    </message>
    <message>
        <location filename="../../../../src/core/utils/GpgUtils.cpp" line="1585"/>
        <source>Revoked</source>
        <translation>已吊銷</translation>
    </message>
    <message>
        <location filename="../../../../src/core/utils/GpgUtils.cpp" line="1587"/>
        <source>Disabled</source>
        <translation>已停用</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::GpgDecryptResultAnalyse</name>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgOpResultInfo.cpp" line="57"/>
        <source>Decrypt</source>
        <translation>解密</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgDecryptResultAnalyse.cpp" line="43"/>
        <source>Decrypt Operation</source>
        <translation>解密操作</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgDecryptResultAnalyse.cpp" line="46"/>
        <source>Success</source>
        <translation>成功</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgDecryptResultAnalyse.cpp" line="48"/>
        <source>Failed</source>
        <translation>失敗</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgDecryptResultAnalyse.cpp" line="52"/>
        <source>Detail</source>
        <translation>詳細資訊</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgDecryptResultAnalyse.cpp" line="57"/>
        <source>Unsupported Algo</source>
        <translation>不支援的演算法</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgDecryptResultAnalyse.cpp" line="80"/>
        <source>Cipher Warning</source>
        <translation>加密演算法警告</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgDecryptResultAnalyse.cpp" line="88"/>
        <source>General State</source>
        <translation>一般狀態</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgDecryptResultAnalyse.cpp" line="95"/>
        <source>File Name</source>
        <translation>檔案名稱</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgDecryptResultAnalyse.cpp" line="98"/>
        <source>MIME</source>
        <translation>MIME</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgDecryptResultAnalyse.cpp" line="99"/>
        <location filename="../../../../src/core/function/result_analyse/GpgDecryptResultAnalyse.cpp" line="102"/>
        <source>false</source>
        <translation>否</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgDecryptResultAnalyse.cpp" line="99"/>
        <location filename="../../../../src/core/function/result_analyse/GpgDecryptResultAnalyse.cpp" line="102"/>
        <source>true</source>
        <translation>是</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgDecryptResultAnalyse.cpp" line="101"/>
        <source>Message Integrity Protection</source>
        <translation>訊息完整性保護</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgDecryptResultAnalyse.cpp" line="106"/>
        <source>Symmetric Encryption Algorithm</source>
        <translation>對稱加密演算法</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgDecryptResultAnalyse.cpp" line="113"/>
        <source>Recipient(s)</source>
        <translation>收件者</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgDecryptResultAnalyse.cpp" line="120"/>
        <source>Recipient</source>
        <translation>收件者</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgDecryptResultAnalyse.cpp" line="135"/>
        <source>Decrypted successfully. The original filename is &quot;%1&quot;.</source>
        <translation>解密成功。原始檔名是 &quot;%1&quot;。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgDecryptResultAnalyse.cpp" line="138"/>
        <source>The message has been decrypted successfully and is now readable.</source>
        <translation>訊息已成功解密，目前可讀取。</translation>
    </message>
    <message>
        <source>Decrypted, but message integrity protection is absent. This may be a legacy message that cannot detect tampering.</source>
        <translation type="vanished">已解密，但缺少訊息完整性保護。這可能是舊版訊息，無法偵測篡改。</translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/core/function/result_analyse/GpgDecryptResultAnalyse.cpp" line="148"/>
        <source>Decrypted, but %n recipient key(s) could not be found in your keyring.</source>
        <translation>
            <numerusform>已解密，但您的金鑰環中找不到 %n 個收件者金鑰。</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgDecryptResultAnalyse.cpp" line="151"/>
        <source>Decrypted with warnings. Please review the details.</source>
        <translation>已解密，但出現警告。請檢視詳細資訊。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgDecryptResultAnalyse.cpp" line="154"/>
        <source>The output was withheld: this message has no integrity protection, so tampering with it cannot be detected. It may be a legacy message.</source>
        <translation>已扣留輸出：此訊息沒有完整性保護，無法偵測其是否遭到竄改。它可能是舊式訊息。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgDecryptResultAnalyse.cpp" line="160"/>
        <source>Decryption failed: %1.</source>
        <translation>解密失敗：%1。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgDecryptResultAnalyse.cpp" line="187"/>
        <source>&lt;unknown&gt;</source>
        <translation>&lt;unknown&gt;</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgDecryptResultAnalyse.cpp" line="195"/>
        <source>Key ID</source>
        <translation>金鑰 ID</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgDecryptResultAnalyse.cpp" line="199"/>
        <source>Subkey</source>
        <translation>子金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgDecryptResultAnalyse.cpp" line="200"/>
        <source>Primary Key</source>
        <translation>主要金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgDecryptResultAnalyse.cpp" line="206"/>
        <source>Public Key Algo</source>
        <translation>公開金鑰演算法</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgDecryptResultAnalyse.cpp" line="208"/>
        <source>Status</source>
        <translation>狀態</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::GpgEncryptResultAnalyse</name>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgOpResultInfo.cpp" line="53"/>
        <source>Encrypt</source>
        <translation>加密</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgEncryptResultAnalyse.cpp" line="43"/>
        <source>Encrypt Operation</source>
        <translation>加密操作</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgEncryptResultAnalyse.cpp" line="46"/>
        <source>Success</source>
        <translation>成功</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgEncryptResultAnalyse.cpp" line="48"/>
        <source>Failed</source>
        <translation>失敗</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgEncryptResultAnalyse.cpp" line="51"/>
        <source>Detail</source>
        <translation>詳細資訊</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgEncryptResultAnalyse.cpp" line="69"/>
        <source>Invalid Recipients</source>
        <translation>無效的收件人</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgEncryptResultAnalyse.cpp" line="74"/>
        <source>Recipients</source>
        <translation>收件人</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgEncryptResultAnalyse.cpp" line="76"/>
        <source>Fingerprint</source>
        <translation>指紋</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgEncryptResultAnalyse.cpp" line="77"/>
        <source>Reason</source>
        <translation>原因</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgEncryptResultAnalyse.cpp" line="90"/>
        <source>Encrypted with warnings. Some recipients could not be added. Please review the invalid recipient list.</source>
        <translation>加密完成但出現警告。部分收件者無法加入，請檢視無效收件者清單。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgEncryptResultAnalyse.cpp" line="92"/>
        <source>Your data has been encrypted. Only the intended recipients can decrypt and read it.</source>
        <translation>您的資料已加密。僅指定的收件者可以解密並閱讀。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgEncryptResultAnalyse.cpp" line="97"/>
        <source>Encryption failed: %1.</source>
        <translation>加密失敗：%1。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GpgOperaHelper.cpp" line="341"/>
        <source>Your data has been encrypted with a passphrase. Anyone who has the passphrase can decrypt and read it.</source>
        <translation>您的資料已使用通關片語加密。任何持有通關片語的人都可以解密並閱讀。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::GpgKeyTableModel</name>
    <message>
        <source>Select</source>
        <translation type="vanished">選取</translation>
    </message>
    <message>
        <location filename="../../../../src/core/model/GpgKeyTableModel.cpp" line="43"/>
        <source>Type</source>
        <translation>類型</translation>
    </message>
    <message>
        <location filename="../../../../src/core/model/GpgKeyTableModel.cpp" line="43"/>
        <source>Name</source>
        <translation>名稱</translation>
    </message>
    <message>
        <location filename="../../../../src/core/model/GpgKeyTableModel.cpp" line="44"/>
        <source>Email Address</source>
        <translation>電子郵件地址</translation>
    </message>
    <message>
        <location filename="../../../../src/core/model/GpgKeyTableModel.cpp" line="44"/>
        <location filename="../../../../src/core/model/GpgKeyTableModel.cpp" line="247"/>
        <source>Usage</source>
        <translation>用途</translation>
    </message>
    <message>
        <location filename="../../../../src/core/model/GpgKeyTableModel.cpp" line="44"/>
        <location filename="../../../../src/core/model/GpgKeyTableModel.cpp" line="248"/>
        <source>Trust</source>
        <translation>信任</translation>
    </message>
    <message>
        <location filename="../../../../src/core/model/GpgKeyTableModel.cpp" line="45"/>
        <source>Key ID</source>
        <translation>金鑰 ID</translation>
    </message>
    <message>
        <location filename="../../../../src/core/model/GpgKeyTableModel.cpp" line="45"/>
        <source>Create Date</source>
        <translation>建立時間</translation>
    </message>
    <message>
        <location filename="../../../../src/core/model/GpgKeyTableModel.cpp" line="45"/>
        <source>Expire Date</source>
        <translation>到期日期</translation>
    </message>
    <message>
        <location filename="../../../../src/core/model/GpgKeyTableModel.cpp" line="46"/>
        <source>Algorithm</source>
        <translation>演算法</translation>
    </message>
    <message>
        <location filename="../../../../src/core/model/GpgKeyTableModel.cpp" line="46"/>
        <source>Subkey(s)</source>
        <translation>子金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/core/model/GpgKeyTableModel.cpp" line="46"/>
        <location filename="../../../../src/core/model/GpgKeyTableModel.cpp" line="249"/>
        <source>Comment</source>
        <translation>註解</translation>
    </message>
    <message>
        <location filename="../../../../src/core/model/GpgKeyTableModel.cpp" line="47"/>
        <source>Status</source>
        <translation>狀態</translation>
    </message>
    <message>
        <location filename="../../../../src/core/model/GpgKeyTableModel.cpp" line="108"/>
        <location filename="../../../../src/core/model/GpgKeyTableModel.cpp" line="168"/>
        <source>Never</source>
        <translation>永不</translation>
    </message>
    <message>
        <location filename="../../../../src/core/model/GpgKeyTableModel.cpp" line="245"/>
        <source>ID</source>
        <translation>ID</translation>
    </message>
    <message>
        <location filename="../../../../src/core/model/GpgKeyTableModel.cpp" line="246"/>
        <source>Algo</source>
        <translation>演算法</translation>
    </message>
    <message>
        <location filename="../../../../src/core/model/GpgKeyTableModel.cpp" line="250"/>
        <source>No Comment</source>
        <translation>無註解</translation>
    </message>
    <message>
        <location filename="../../../../src/core/model/GpgKeyTableModel.cpp" line="256"/>
        <source>SubKeys (up to 8):</source>
        <translation>子金鑰 (最多 8 個):</translation>
    </message>
    <message>
        <location filename="../../../../src/core/model/GpgKeyTableModel.cpp" line="262"/>
        <source>ID: %1 | Algo: %2 | Usage: %3</source>
        <translation>ID: %1 | 演算法: %2 | 用途: %3</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::GpgKeyTreeModel</name>
    <message>
        <location filename="../../../../src/core/model/GpgKeyTreeModel.cpp" line="56"/>
        <source>Select</source>
        <translation>選取</translation>
    </message>
    <message>
        <location filename="../../../../src/core/model/GpgKeyTreeModel.cpp" line="57"/>
        <source>Type</source>
        <translation>類型</translation>
    </message>
    <message>
        <location filename="../../../../src/core/model/GpgKeyTreeModel.cpp" line="58"/>
        <source>Identity</source>
        <translation>身份</translation>
    </message>
    <message>
        <location filename="../../../../src/core/model/GpgKeyTreeModel.cpp" line="59"/>
        <source>Key ID</source>
        <translation>金鑰 ID</translation>
    </message>
    <message>
        <location filename="../../../../src/core/model/GpgKeyTreeModel.cpp" line="60"/>
        <source>Usage</source>
        <translation>用途</translation>
    </message>
    <message>
        <location filename="../../../../src/core/model/GpgKeyTreeModel.cpp" line="61"/>
        <source>Algorithm</source>
        <translation>演算法</translation>
    </message>
    <message>
        <location filename="../../../../src/core/model/GpgKeyTreeModel.cpp" line="62"/>
        <source>Create Date</source>
        <translation>建立時間</translation>
    </message>
    <message>
        <location filename="../../../../src/core/model/GpgKeyTreeModel.cpp" line="336"/>
        <source>(already shown above)</source>
        <translation>選取</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::GpgSignResultAnalyse</name>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgSignResultAnalyse.cpp" line="47"/>
        <source>Sign Operation</source>
        <translation>簽章操作</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgSignResultAnalyse.cpp" line="50"/>
        <source>Success</source>
        <translation>成功</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgSignResultAnalyse.cpp" line="52"/>
        <source>Failed</source>
        <translation>失敗</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgSignResultAnalyse.cpp" line="55"/>
        <source>Detail</source>
        <translation>詳細資訊</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgSignResultAnalyse.cpp" line="66"/>
        <source>New Signature</source>
        <translation>新簽章</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgSignResultAnalyse.cpp" line="69"/>
        <source>Sign Mode</source>
        <translation>簽章模式</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgSignResultAnalyse.cpp" line="89"/>
        <location filename="../../../../src/core/function/result_analyse/GpgSignResultAnalyse.cpp" line="103"/>
        <source>Signed By</source>
        <translation>簽章者</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgSignResultAnalyse.cpp" line="93"/>
        <location filename="../../../../src/core/function/result_analyse/GpgSignResultAnalyse.cpp" line="96"/>
        <source>Key ID</source>
        <translation>金鑰 ID</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgSignResultAnalyse.cpp" line="94"/>
        <source>Subkey</source>
        <translation>子金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgSignResultAnalyse.cpp" line="97"/>
        <source>Primary Key</source>
        <translation>主金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgSignResultAnalyse.cpp" line="99"/>
        <source>Key Create Date</source>
        <translation>金鑰建立日期</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgSignResultAnalyse.cpp" line="104"/>
        <source>&lt;unknown&gt;</source>
        <translation>&lt;unknown&gt;</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgSignResultAnalyse.cpp" line="111"/>
        <location filename="../../../../src/core/function/result_analyse/GpgSignResultAnalyse.cpp" line="115"/>
        <source>Sign Date</source>
        <translation>簽章日期</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgSignResultAnalyse.cpp" line="137"/>
        <source>Signer</source>
        <translation>簽章者</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgSignResultAnalyse.cpp" line="156"/>
        <source>Signed by %1. Recipients can verify this data came from you and was not altered.</source>
        <translation>由 %1 簽署。收件者可驗證此資料確實來自您且未被篡改。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgSignResultAnalyse.cpp" line="158"/>
        <source>, </source>
        <translation>，</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgSignResultAnalyse.cpp" line="161"/>
        <source>A digital signature has been created. Recipients can verify this data came from you and was not altered.</source>
        <translation>已建立數位簽章。收件者可驗證此資料確實來自您且未被篡改。</translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/core/function/result_analyse/GpgSignResultAnalyse.cpp" line="167"/>
        <source>Signing completed, but %n signer(s) could not be used. Please review the details.</source>
        <translation>
            <numerusform>簽署完成，但 %n 位簽署者無法使用。請檢視詳細資訊。</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgSignResultAnalyse.cpp" line="172"/>
        <source>Signing completed with warnings. Please review the details.</source>
        <translation>簽署完成，但出現警告。請檢視詳細資訊。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgSignResultAnalyse.cpp" line="177"/>
        <source>Signing failed: %1.</source>
        <translation>簽署失敗：%1。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgSignResultAnalyse.cpp" line="107"/>
        <source>Public Key Algo</source>
        <translation>公開金鑰演算法</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgOpResultInfo.cpp" line="61"/>
        <source>Sign</source>
        <translation>簽署</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgSignResultAnalyse.cpp" line="109"/>
        <source>Hash Algo</source>
        <translation>雜湊演算法</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgSignResultAnalyse.cpp" line="111"/>
        <source>UTC</source>
        <translation>UTC</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgSignResultAnalyse.cpp" line="115"/>
        <source>Localized</source>
        <translation>本地化</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgSignResultAnalyse.cpp" line="131"/>
        <source>Invalid Signers</source>
        <translation>無效的簽章者</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgSignResultAnalyse.cpp" line="103"/>
        <location filename="../../../../src/core/function/result_analyse/GpgSignResultAnalyse.cpp" line="139"/>
        <source>Fingerprint</source>
        <translation>指紋</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgSignResultAnalyse.cpp" line="142"/>
        <source>Reason</source>
        <translation>原因</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::GpgVerifyResultAnalyse</name>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="45"/>
        <source>Verify Operation</source>
        <translation>驗證操作</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="48"/>
        <source>Success</source>
        <translation>成功</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="50"/>
        <source>Failed</source>
        <translation>失敗</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="63"/>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="68"/>
        <source>Signed On</source>
        <translation>簽章日期</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="63"/>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="429"/>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="469"/>
        <source>UTC</source>
        <translation>UTC</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="68"/>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="432"/>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="472"/>
        <source>Localized</source>
        <translation>本地時間</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="74"/>
        <source>Signatures List</source>
        <translation>簽章列表</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="81"/>
        <source>Signature [%1]:</source>
        <translation>簽章 [%1]：</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="82"/>
        <source>Status</source>
        <translation>狀態</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="135"/>
        <source>Tips</source>
        <translation>提示</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="421"/>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="460"/>
        <source>Fingerprint</source>
        <translation>指紋</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="423"/>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="461"/>
        <source>&lt;unknown&gt;</source>
        <translation>&lt;unknown&gt;</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="429"/>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="432"/>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="469"/>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="472"/>
        <source>Sign Date</source>
        <translation>簽章日期</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="143"/>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="450"/>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="453"/>
        <source>Key ID</source>
        <translation>金鑰 ID</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgOpResultInfo.cpp" line="65"/>
        <source>Verify</source>
        <translation>驗證</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="53"/>
        <source>Detail</source>
        <translation>詳細資訊</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="85"/>
        <source>Invalid Signature</source>
        <translation>無效簽章</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="87"/>
        <source>This signature could not be verified</source>
        <translation>無法驗證此簽章</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="100"/>
        <source>Valid</source>
        <translation>有效</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="102"/>
        <source>Fully Valid</source>
        <translation>完全有效</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="104"/>
        <source>Valid but with Issues</source>
        <translation>有效但存在問題</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="106"/>
        <source>Valid but Not Fully Trusted</source>
        <translation>有效但未完全信任</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="112"/>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="291"/>
        <source>Signature has expired</source>
        <translation>簽章已過期</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="115"/>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="293"/>
        <source>Signing key is missing</source>
        <translation>遺失簽章金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="118"/>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="295"/>
        <source>Signing key has been revoked</source>
        <translation>簽章金鑰已被撤銷</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="121"/>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="297"/>
        <source>Signing key has expired</source>
        <translation>簽章金鑰已過期</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="124"/>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="299"/>
        <source>Certificate revocation list is missing</source>
        <translation>遺失憑證撤銷清單 (CRL)</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="128"/>
        <source>Warnings</source>
        <translation>警告</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="136"/>
        <source>Adjust trust level to make it fully valid</source>
        <translation>調整信任等級以使其完全有效</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="144"/>
        <source>not present in keyring</source>
        <translation>未存在於金鑰環中</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="151"/>
        <source>Cannot Verify due to Key Missing</source>
        <translation>因遺失金鑰無法驗證</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="153"/>
        <source>The public key needed to verify this signature is not available</source>
        <translation>驗證此簽章所需的公開金鑰不可用</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="162"/>
        <source>Key Revoked</source>
        <translation>金鑰已撤銷</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="164"/>
        <source>The signature is mathematically valid but the signing key has been revoked</source>
        <translation>簽章在數學上有效，但簽章金鑰已被撤銷</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="173"/>
        <source>Signature Expired</source>
        <translation>簽章已過期</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="174"/>
        <source>The signature is valid but has expired</source>
        <translation>簽章有效但已過期</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="182"/>
        <source>Signing Key Expired</source>
        <translation>簽章金鑰已過期</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="187"/>
        <source>The signing key had already expired when this signature was made</source>
        <translation>建立此簽章時，簽章金鑰已經過期</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="193"/>
        <source>The signature is valid but the signing key has expired</source>
        <translation>簽章有效但簽章金鑰已過期</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="202"/>
        <source>Signing Key Not Authorized</source>
        <translation>簽章金鑰未獲授權</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="204"/>
        <source>The signature is mathematically valid but the certificate does not authorize this key to sign</source>
        <translation>簽章在數學上有效，但憑證未授權此金鑰進行簽署</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="213"/>
        <source>Verification Error</source>
        <translation>驗證錯誤</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="215"/>
        <source>An error occurred during signature verification</source>
        <translation>簽章驗證期間發生錯誤</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="222"/>
        <source>Unknown Error</source>
        <translation>未知錯誤</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="223"/>
        <source>Key Fingerprint</source>
        <translation>金鑰指紋</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="230"/>
        <source>Verification process stopped due to errors.</source>
        <translation>驗證程序因錯誤而停止。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="243"/>
        <source>No verifiable signatures were found in the data.</source>
        <translation>資料中未找到可驗證的簽章。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="317"/>
        <source>Signing key is not authorized by its certificate</source>
        <translation>簽章金鑰未獲其憑證授權</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="355"/>
        <source>The signature is valid. The data has not been tampered with.</source>
        <translation>簽章有效。資料未遭竄改。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="357"/>
        <source>The signature by %1 is valid. The data has not been tampered with.</source>
        <translation>%1 的簽章有效。資料未遭竄改。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="365"/>
        <source>The signature is fully valid and trusted. The data has not been tampered with.</source>
        <translation>簽章完全有效且受信任。資料未被篡改。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="367"/>
        <source>The signature by %1 is fully valid and trusted. The data has not been tampered with.</source>
        <translation>%1 的簽章完全有效且受信任。資料未被篡改。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="372"/>
        <source>The signature is valid, but the signing key is not fully trusted. You may need to set a higher trust level.</source>
        <translation>簽章有效，但簽署金鑰尚未完全受信任。您可能需要設定較高的信任層級。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="378"/>
        <source>Verification incomplete. The signing key is not in your keyring. Please import the signer&apos;s public key.</source>
        <translation>驗證未完成。簽署金鑰不在您的金鑰環中。請匯入簽署者的公鑰。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="382"/>
        <source>The signature is valid but the signing key is not fully trusted. Consider setting a higher trust level for that key.</source>
        <translation>簽章有效，但簽署金鑰尚未完全受信任。建議為該金鑰設定較高的信任層級。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="386"/>
        <source>Verification completed with warnings. Please review the details.</source>
        <translation>驗證已完成，但附有警告。請檢視詳細資訊。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="392"/>
        <source>Invalid signature detected. The data may have been tampered with or the signature is corrupt.</source>
        <translation>偵測到無效簽章。資料可能已被篡改，或簽章已損毀。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="396"/>
        <source>Signature verification failed. The signing key is not authorized to make signatures.</source>
        <translation>簽章驗證失敗。簽章金鑰未獲授權進行簽署。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="400"/>
        <source>Signature verification failed. The signing key has been revoked.</source>
        <translation>簽章驗證失敗。簽署金鑰已被吊銷。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="404"/>
        <source>Signature verification failed. This signature has expired.</source>
        <translation>簽章驗證失敗。此簽章已過期。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="407"/>
        <source>Signature verification failed. The signing key has expired.</source>
        <translation>簽章驗證失敗。簽署金鑰已過期。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="410"/>
        <source>Cannot verify. The signing key is not available in your keyring.</source>
        <translation>無法驗證。您的金鑰環中找不到簽署金鑰。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="414"/>
        <source>Signature verification failed. Please review the details.</source>
        <translation>簽章驗證失敗。請檢視詳細資訊。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="451"/>
        <source>Subkey</source>
        <translation>子金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="454"/>
        <source>Primary Key</source>
        <translation>主要金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="456"/>
        <source>Key Create Date</source>
        <translation>金鑰建立日期</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="239"/>
        <source>Could not find information that can be used for verification.</source>
        <translation>找不到可用於驗證的資訊。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="421"/>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="447"/>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="460"/>
        <source>Signed By</source>
        <translation>簽章者</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="426"/>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="466"/>
        <source>Public Key Algo</source>
        <translation>公開金鑰演算法</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="428"/>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="468"/>
        <source>Hash Algo</source>
        <translation>雜湊演算法</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="114"/>
        <source>Signing Key Not to Be Trusted</source>
        <translation>簽署金鑰不可信任</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="130"/>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="330"/>
        <source>GnuPG marks the signing key as never valid: the signature may be a forgery</source>
        <translation>GnuPG 將簽署金鑰標記為永遠無效：此簽章可能是偽造的</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="237"/>
        <source>Weak Hash Algorithm</source>
        <translation>雜湊演算法過弱</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="239"/>
        <source>The signature relies on %1, a hash algorithm too weak to trust, so it is not accepted</source>
        <translation>此簽章依賴 %1，這是過弱而無法信任的雜湊演算法，因此不予接受</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="244"/>
        <source>Unsupported Algorithm</source>
        <translation>不支援的演算法</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="246"/>
        <source>The signature uses an algorithm that cannot be checked here, so it is not accepted</source>
        <translation>此簽章使用無法在此檢查的演算法，因此不予接受</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="380"/>
        <source>Signature relies on a weak hash algorithm (%1)</source>
        <translation>簽章依賴過弱的雜湊演算法（%1）</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="385"/>
        <source>Signature uses an algorithm that cannot be checked here</source>
        <translation>簽章使用無法在此檢查的演算法</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="440"/>
        <source>The signature was valid when it was made, but the signing key has expired since.</source>
        <translation>此簽章在建立時有效，但簽章金鑰自那時起已過期。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="464"/>
        <source>Verification failed. GnuPG marks the signing key as never valid, so the signature may be a forgery.</source>
        <translation>驗證失敗。GnuPG 將簽署金鑰標記為永遠無效，因此此簽章可能是偽造的。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="468"/>
        <source>Verification failed. The signature uses an algorithm that cannot be checked here.</source>
        <translation>驗證失敗。此簽章使用無法在此檢查的演算法。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="472"/>
        <source>Verification failed. The signature relies on a hash algorithm too weak to trust.</source>
        <translation>驗證失敗。此簽章依賴過弱而無法信任的雜湊演算法。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::KeyGenProfile</name>
    <message>
        <location filename="../../../../src/ui/function/KeyGenProfile.cpp" line="211"/>
        <source>DSA-2048 + ELG-2048 (Deprecated)</source>
        <translation>DSA-2048 + ELG-2048（已棄用）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenProfile.cpp" line="213"/>
        <source>Old algorithms kept only to read very old keys. Do not use for new keys.</source>
        <translation>舊演算法僅保留用於讀取非常舊的金鑰。請勿用於新金鑰。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenProfile.cpp" line="221"/>
        <source>Ed25519 / X25519 (Modern &amp; Fast)</source>
        <translation>Ed25519 / X25519（現代 &amp; 快速）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenProfile.cpp" line="223"/>
        <source>Small, fast keys that every current OpenPGP program understands. The best choice for most people.</source>
        <translation>小巧快速的金鑰，目前所有 OpenPGP 程式都能使用。對大多數人來說是最佳選擇。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenProfile.cpp" line="228"/>
        <source>Ed448 / X448 (High Security)</source>
        <translation>Ed448 / X448（高安全性）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenProfile.cpp" line="230"/>
        <source>A larger curve with a higher security margin. Some older programs cannot use it.</source>
        <translation>較大的曲線，具有更高的安全邊際。部分較舊的程式無法使用。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenProfile.cpp" line="235"/>
        <source>RSA-3072 (Balanced Compatibility)</source>
        <translation>RSA-3072（平衡相容性）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenProfile.cpp" line="237"/>
        <source>Works with almost every OpenPGP program, including old ones. Slower and larger than elliptic curves.</source>
        <translation>幾乎可與所有 OpenPGP 程式搭配使用，包括舊版程式。比橢圓曲線更慢且更大。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenProfile.cpp" line="242"/>
        <source>RSA-4096 (High Compatibility)</source>
        <translation>RSA-4096（高相容性）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenProfile.cpp" line="244"/>
        <source>The widest compatibility with a larger safety margin. Slow to generate and use.</source>
        <translation>最廣泛的相容性，並具有更大的安全邊際。產生與使用速度較慢。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenProfile.cpp" line="248"/>
        <source>NIST P-384 (Standard ECC)</source>
        <translation>NIST P-384（標準 ECC）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenProfile.cpp" line="250"/>
        <source>Elliptic curves from the NIST standard, for places that require them.</source>
        <translation>來自 NIST 標準的橢圓曲線，適用於要求使用它們的場合。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenProfile.cpp" line="254"/>
        <source>Brainpool P-256 (EU Standard ECC)</source>
        <translation>Brainpool P-256（歐盟標準 ECC）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenProfile.cpp" line="256"/>
        <source>Elliptic curves required by some European standards and authorities.</source>
        <translation>部分歐洲標準與主管機關要求的橢圓曲線。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenProfile.cpp" line="263"/>
        <source>Ed25519 / ML-KEM-768 + X25519 (PQC Encryption Hybrid)</source>
        <translation>Ed25519 / ML-KEM-768 + X25519（PQC 混合式加密）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenProfile.cpp" line="266"/>
        <source>Messages to you stay safe even against future quantum computers. Needs a recent OpenPGP program on the sender&apos;s side.</source>
        <translation>即使面對未來的量子電腦，傳送給您的訊息仍能保持安全。寄件者端需要較新的 OpenPGP 程式。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenProfile.cpp" line="273"/>
        <source>Ed448 / ML-KEM-1024 + X448 (PQC Encryption Hybrid)</source>
        <translation>Ed448 / ML-KEM-1024 + X448（PQC 混合式加密）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenProfile.cpp" line="276"/>
        <source>Quantum-resistant encryption at the highest level. Needs a recent OpenPGP program on the sender&apos;s side.</source>
        <translation>最高等級的抗量子加密。寄件者端需要較新的 OpenPGP 程式。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenProfile.cpp" line="284"/>
        <source>ML-DSA-65 + Ed25519 / ML-KEM-768 + X25519 (Full PQC Hybrid)</source>
        <translation>ML-DSA-65 + Ed25519 / ML-KEM-768 + X25519（完整 PQC 混合）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenProfile.cpp" line="287"/>
        <source>Quantum-resistant signatures and encryption. Uses the new v6 key format, which few programs read yet.</source>
        <translation>抗量子簽章與加密。使用新的 v6 金鑰格式，目前少有程式能讀取。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenProfile.cpp" line="293"/>
        <source>ML-DSA-87 + Ed448 / ML-KEM-1024 + X448 (Full PQC Hybrid)</source>
        <translation>ML-DSA-87 + Ed448 / ML-KEM-1024 + X448（完整 PQC 混合）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenProfile.cpp" line="296"/>
        <source>Quantum-resistant at the highest level. Uses the new v6 key format, which few programs read yet.</source>
        <translation>最高等級的抗量子能力。使用新的 v6 金鑰格式，目前少有程式能讀取。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenProfile.cpp" line="300"/>
        <source>RSA-2048 (Legacy Compatibility)</source>
        <translation>RSA-2048（舊版相容性）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenProfile.cpp" line="302"/>
        <source>Only for systems that accept nothing newer. Its safety margin is shrinking.</source>
        <translation>僅供不接受更新演算法的系統使用。其安全餘裕正在縮小。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::KeyGenerateInfo</name>
    <message>
        <location filename="../../../../src/core/model/GpgKeyGenerateInfo.cpp" line="186"/>
        <source>None</source>
        <translation>無</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::Module::GlobalRegisterTableTreeModel::Impl</name>
    <message>
        <location filename="../../../../src/core/module/GlobalRegisterTable.cpp" line="308"/>
        <source>Leaf</source>
        <translation>葉節點</translation>
    </message>
    <message>
        <location filename="../../../../src/core/module/GlobalRegisterTable.cpp" line="312"/>
        <source>Namespace</source>
        <translation>命名空間</translation>
    </message>
    <message>
        <location filename="../../../../src/core/module/GlobalRegisterTable.cpp" line="344"/>
        <source>Empty</source>
        <translation>空</translation>
    </message>
    <message>
        <location filename="../../../../src/core/module/GlobalRegisterTable.cpp" line="349"/>
        <source>String</source>
        <translation>字串</translation>
    </message>
    <message>
        <location filename="../../../../src/core/module/GlobalRegisterTable.cpp" line="353"/>
        <source>Boolean</source>
        <translation>布林值</translation>
    </message>
    <message>
        <location filename="../../../../src/core/module/GlobalRegisterTable.cpp" line="359"/>
        <source>Integer</source>
        <translation>整數</translation>
    </message>
    <message>
        <location filename="../../../../src/core/module/GlobalRegisterTable.cpp" line="363"/>
        <source>Number</source>
        <translation>數字</translation>
    </message>
    <message>
        <location filename="../../../../src/core/module/GlobalRegisterTable.cpp" line="366"/>
        <source>Unsupported</source>
        <translation>不支援</translation>
    </message>
    <message>
        <location filename="../../../../src/core/module/GlobalRegisterTable.cpp" line="411"/>
        <source>&lt;UNSUPPORTED&gt;</source>
        <translation>&lt;UNSUPPORTED&gt;</translation>
    </message>
    <message>
        <location filename="../../../../src/core/module/GlobalRegisterTable.cpp" line="448"/>
        <source>Key</source>
        <translation>金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/core/module/GlobalRegisterTable.cpp" line="451"/>
        <source>Type</source>
        <translation>類型</translation>
    </message>
    <message>
        <location filename="../../../../src/core/module/GlobalRegisterTable.cpp" line="455"/>
        <source>Value Type</source>
        <translation>數值類型</translation>
    </message>
    <message>
        <location filename="../../../../src/core/module/GlobalRegisterTable.cpp" line="459"/>
        <source>Value</source>
        <translation>數值</translation>
    </message>
    <message>
        <location filename="../../../../src/core/module/GlobalRegisterTable.cpp" line="463"/>
        <source>Version</source>
        <translation>版本</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::SettingItem</name>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="74"/>
        <source>Default OpenPGP engine</source>
        <translation>預設 OpenPGP 引擎</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="83"/>
        <source>Use a custom GnuPG installation</source>
        <translation>使用自訂的 GnuPG 安裝</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="93"/>
        <source>Custom GnuPG installation</source>
        <translation>自訂 GnuPG 安裝</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="103"/>
        <source>GPGME debug log</source>
        <translation>GPGME 偵錯記錄</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="111"/>
        <source>Stop GnuPG daemons on exit</source>
        <translation>結束時停止 GnuPG 常駐程式</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="119"/>
        <source>Binary output for file operations</source>
        <translation>檔案操作使用二進位輸出</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="128"/>
        <source>Keep GnuPG offline</source>
        <translation>讓 GnuPG 保持離線</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="135"/>
        <source>Forget cached passphrases on exit</source>
        <translation>結束時清除快取的通關片語</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="146"/>
        <source>Passphrase cache time</source>
        <translation>通關片語快取時間</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="153"/>
        <source>Longest passphrase cache time</source>
        <translation>通關片語最長快取時間</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="161"/>
        <source>Passphrase prompt timeout</source>
        <translation>通關片語提示逾時</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="169"/>
        <source>Passphrase requester grace period</source>
        <translation>通關片語要求寬限期</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="177"/>
        <source>Argon2 key derivation strength</source>
        <translation>Argon2 金鑰衍生強度</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="187"/>
        <source>Confirm before importing keys</source>
        <translation>匯入金鑰前確認</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="196"/>
        <source>Single recipient mode</source>
        <translation>單一收件者模式</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="203"/>
        <source>Confirm encrypting to several recipients</source>
        <translation>加密給多個收件者前確認</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="212"/>
        <source>Remember checked keys</source>
        <translation>記住已勾選的金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="220"/>
        <source>Undoable operations</source>
        <translation>可復原的操作</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="227"/>
        <source>Restore text editor pages</source>
        <translation>還原文字編輯器頁面</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="235"/>
        <source>Default workspace view</source>
        <translation>預設工作區檢視</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="243"/>
        <source>File panel starting folder</source>
        <translation>檔案面板起始資料夾</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="252"/>
        <source>Show the file type column</source>
        <translation>顯示檔案類型欄</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="260"/>
        <source>Days before a key counts as expiring soon</source>
        <translation>金鑰視為即將到期的天數</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="268"/>
        <source>Fetch missing keys automatically</source>
        <translation>自動取得缺少的金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="277"/>
        <source>Which modules to load</source>
        <translation>要載入的模組</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="287"/>
        <source>Language</source>
        <translation>語言</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="295"/>
        <source>Theme</source>
        <translation>主題</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="303"/>
        <source>Show the first-run wizard</source>
        <translation>顯示首次執行精靈</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="313"/>
        <source>Log level</source>
        <translation>記錄等級</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="322"/>
        <source>Log lines kept in memory</source>
        <translation>記憶體中保留的記錄行數</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="333"/>
        <source>Secure level</source>
        <translation>安全等級</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="341"/>
        <source>Application key protection</source>
        <translation>應用程式金鑰保護</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="353"/>
        <source>System credential store (legacy)</source>
        <translation>系統認證資訊存放區（舊版）</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="363"/>
        <source>Where profile files are opened</source>
        <translation>開啟設定檔的位置</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="373"/>
        <source>Never check for updates</source>
        <translation>永不檢查更新</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="380"/>
        <source>Use a proxy</source>
        <translation>使用代理伺服器</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="386"/>
        <source>Proxy type</source>
        <translation>代理伺服器類型</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="392"/>
        <source>Proxy host</source>
        <translation>代理伺服器主機</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="398"/>
        <source>Proxy port</source>
        <translation>代理伺服器連接埠</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="404"/>
        <source>Proxy user name</source>
        <translation>代理伺服器使用者名稱</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="411"/>
        <source>Proxy password</source>
        <translation>代理伺服器密碼</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="420"/>
        <source>Workspace folder</source>
        <translation>工作區資料夾</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="539"/>
        <source>OpenPGP engine and GnuPG</source>
        <translation>OpenPGP 引擎與 GnuPG</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="542"/>
        <source>rPGP passphrase handling</source>
        <translation>rPGP 通關片語處理</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="545"/>
        <source>Everyday behaviour</source>
        <translation>日常行為</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="548"/>
        <source>Language and appearance</source>
        <translation>語言與外觀</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="551"/>
        <source>Diagnostics</source>
        <translation>診斷</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="554"/>
        <source>Key protection</source>
        <translation>金鑰保護</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="557"/>
        <source>Network and proxy</source>
        <translation>網路與代理伺服器</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="560"/>
        <source>Workspace</source>
        <translation>工作區</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="563"/>
        <source>Remembered layout</source>
        <translation>記住的版面配置</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="574"/>
        <source>Which engine runs, which GnuPG it uses, and how GnuPG behaves.</source>
        <translation>使用哪個引擎、使用哪個 GnuPG，以及 GnuPG 的行為方式。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="578"/>
        <source>How long passphrases are kept and how keys are derived.</source>
        <translation>通關片語保留多久，以及金鑰如何衍生。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="582"/>
        <source>Confirmations, recipients, the editor and the file panel.</source>
        <translation>確認提示、收件者、編輯器與檔案面板。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="586"/>
        <source>Language, theme and the first-run wizard.</source>
        <translation>語言、主題與首次執行精靈。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="590"/>
        <source>How much is written to the log.</source>
        <translation>寫入記錄的詳細程度。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="593"/>
        <source>How this profile&apos;s own key is protected.</source>
        <translation>此設定檔自身金鑰的保護方式。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="597"/>
        <source>Update checks and the proxy.</source>
        <translation>更新檢查與代理伺服器。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="600"/>
        <source>Where files are kept.</source>
        <translation>檔案的存放位置。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="603"/>
        <source>Remembered tab orders and column choices.</source>
        <translation>記住的分頁順序與欄位選擇。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::Shell::KeyPresentation</name>
    <message>
        <location filename="../../../../src/ui/main_window/KeyActionState.cpp" line="61"/>
        <source>The secret of this key&apos;s primary key is not here, so the key cannot be changed here.</source>
        <translation>此金鑰主金鑰的私鑰不在這裡，因此無法在此變更此金鑰。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyActionState.cpp" line="66"/>
        <source>This key has been revoked and is changed no more.</source>
        <translation>此金鑰已被吊銷，無法再變更。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="154"/>
        <source>Delete this key?</source>
        <translation>刪除此金鑰？</translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="156"/>
        <source>Delete these %n keys?</source>
        <translation>
            <numerusform>刪除這 %n 個金鑰？</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="163"/>
        <source>This is your own key: its secret key is deleted with it. Without it you can no longer read messages encrypted to it or sign with it. Back it up first if you may need it again. This cannot be undone.</source>
        <translation>這是您自己的金鑰：它的私鑰會一併被刪除。少了它，您將無法再讀取加密給它的訊息，也無法用它簽署。如果您日後可能還需要它，請先備份。此操作無法復原。</translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="169"/>
        <source>%n of them are your own keys: their secret keys are deleted with them. Without them you can no longer read messages encrypted to them or sign with them. Back them up first if you may need them again. This cannot be undone.</source>
        <translation>
            <numerusform>其中有 %n 個是您自己的金鑰：它們的私鑰會一併被刪除。少了它們，您將無法再讀取加密給它們的訊息，也無法用它們簽署。如果您日後可能還需要它們，請先備份。此操作無法復原。</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="179"/>
        <source>Only the key groups are deleted; the keys in them stay.</source>
        <translation>只會刪除金鑰群組，其中的金鑰會保留。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="183"/>
        <source>You will no longer be able to encrypt to this key or check its signatures until you import it again.</source>
        <translation>您將無法再加密給此金鑰或檢查它的簽章，直到您再次匯入它。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="188"/>
        <source>You will no longer be able to encrypt to these keys or check their signatures until you import them again.</source>
        <translation>您將無法再加密給這些金鑰或檢查它們的簽章，直到您再次匯入它們。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI</name>
    <message>
        <location filename="../../../../src/ui/function/KeyGenerateHelper.cpp" line="270"/>
        <source>Short Name</source>
        <translation>短名稱</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenerateHelper.cpp" line="271"/>
        <source>The name &quot;%1&quot; is shorter than five characters. Short names are allowed, but they are often a typo and make the key harder for others to recognise.

Do you want to continue?</source>
        <translation>名稱「%1」少於五個字元。短名稱雖然允許，但常為拼寫錯誤，且會使他人更難辨識此金鑰。

是否繼續？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/MoveKeyToCard.cpp" line="50"/>
        <source>Signature (OPENPGP.1)</source>
        <translation>簽章 (OPENPGP.1)</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/MoveKeyToCard.cpp" line="53"/>
        <source>Encryption (OPENPGP.2)</source>
        <translation>加密 (OPENPGP.2)</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/MoveKeyToCard.cpp" line="56"/>
        <source>Authentication (OPENPGP.3)</source>
        <translation>驗證 (OPENPGP.3)</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/MoveKeyToCard.cpp" line="75"/>
        <source>Select Card Slot</source>
        <translation>選擇卡槽</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/MoveKeyToCard.cpp" line="76"/>
        <source>This key can be stored in more than one slot. Where should it be stored?</source>
        <translation>此金鑰可儲存於多個卡槽。應儲存於哪個卡槽？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/MoveKeyToCard.cpp" line="97"/>
        <source>No Smart Card</source>
        <translation>無智慧卡</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/MoveKeyToCard.cpp" line="98"/>
        <source>No OpenPGP smart card was detected. Insert a card and try again.</source>
        <translation>未偵測到 OpenPGP 智慧卡。請插入卡片後重試。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/MoveKeyToCard.cpp" line="108"/>
        <source>Select Smart Card</source>
        <translation>選擇智慧卡</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/MoveKeyToCard.cpp" line="109"/>
        <source>Move the key to which card?</source>
        <translation>將金鑰移至哪張卡片？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/MoveKeyToCard.cpp" line="124"/>
        <source>Back Up Secret Key</source>
        <translation>備份私鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/MoveKeyToCard.cpp" line="125"/>
        <source>Do you want to export a backup of the secret key before moving it to the card? After the move the key can only be used through the card.</source>
        <translation>您是否要在將私鑰移至智慧卡前先匯出其備份？移動後，此金鑰僅能透過智慧卡使用。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/MoveKeyToCard.cpp" line="130"/>
        <source>Back Up First</source>
        <translation>先備份</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/MoveKeyToCard.cpp" line="133"/>
        <source>Continue Without Backup</source>
        <translation>繼續但不備份</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/MoveKeyToCard.cpp" line="155"/>
        <source>Export Secret Key Backup</source>
        <translation>匯出私鑰備份</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/MoveKeyToCard.cpp" line="158"/>
        <source>Key Files</source>
        <translation>金鑰檔案</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/MoveKeyToCard.cpp" line="164"/>
        <source>Export Error</source>
        <translation>匯出錯誤</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/MoveKeyToCard.cpp" line="165"/>
        <source>Couldn&apos;t open %1 for writing</source>
        <translation>無法開啟 %1 進行寫入</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/MoveKeyToCard.cpp" line="187"/>
        <source>Move Key to Smart Card</source>
        <translation>將金鑰移至智慧卡</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/MoveKeyToCard.cpp" line="191"/>
        <source>&lt;h3&gt;You are about to move a private key onto a smart card.&lt;/h3&gt;&lt;b&gt;KeyID:&lt;/b&gt; %1&lt;br/&gt;&lt;br/&gt;This &lt;b&gt;moves&lt;/b&gt; the key: its private part is removed from this computer and only a card reference (stub) remains. Afterwards the key can only be used through the card. This action is &lt;b&gt;irreversible&lt;/b&gt;.&lt;br/&gt;&lt;br/&gt;Do you want to continue?</source>
        <translation>&lt;h3&gt;您即將把私鑰移至智慧卡。&lt;/h3&gt;&lt;b&gt;金鑰ID：&lt;/b&gt;%1&lt;br/&gt;&lt;br/&gt;此動作會&lt;b&gt;移動&lt;/b&gt;金鑰：其私密部分將從此電腦移除，僅留下卡片參照（存根）。之後此金鑰僅能透過智慧卡使用。此操作&lt;b&gt;不可逆&lt;/b&gt;。&lt;br/&gt;&lt;br/&gt;您是否要繼續？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/MoveKeyToCard.cpp" line="214"/>
        <source>This key has no capability that can be stored on a smart card.</source>
        <translation>此金鑰不具備可儲存於智慧卡的功能。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/MoveKeyToCard.cpp" line="242"/>
        <source>The key was moved to the smart card successfully.</source>
        <translation>金鑰已成功移至智慧卡。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GpgErrorMessageBox.cpp" line="40"/>
        <source>Success</source>
        <translation>成功</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GpgErrorMessageBox.cpp" line="53"/>
        <source>Failure</source>
        <translation>失敗</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ImportKey.cpp" line="77"/>
        <location filename="../../../../src/ui/function/ImportKey.cpp" line="87"/>
        <location filename="../../../../src/ui/function/ShowKeyDetails.cpp" line="41"/>
        <source>Error</source>
        <translation>錯誤</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ImportKey.cpp" line="67"/>
        <source>Open Key</source>
        <translation>開啟金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/OpenPGPEnvGuard.cpp" line="51"/>
        <source>No Usable Key Database</source>
        <translation>無可用金鑰資料庫</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/OpenPGPEnvGuard.cpp" line="53"/>
        <source>None of the configured key databases could be opened. This usually means the folder was moved or deleted, or is on a drive that is not currently available.</source>
        <translation>所有設定的金鑰資料庫都無法開啟。這通常表示資料夾已被移動或刪除，或位於目前無法使用的磁碟機上。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/OpenPGPEnvGuard.cpp" line="59"/>
        <source>You can change where your key databases live in Settings, under Key Databases. Details: %1</source>
        <translation>您可以在「設定」的「金鑰資料庫」下變更金鑰資料庫的位置。詳細資訊：%1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/OpenPGPEnvGuard.cpp" line="68"/>
        <source>Cannot Prepare Application Data</source>
        <translation>無法準備應用程式資料</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/OpenPGPEnvGuard.cpp" line="70"/>
        <source>GpgFrontend could not set up the folders it needs to store its data. Please check that the application data folder is writable. Details: %1</source>
        <translation>GpgFrontend 無法設定儲存資料所需的資料夾。請檢查應用程式資料夾是否可寫入。詳細資訊：%1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/OpenPGPEnvGuard.cpp" line="79"/>
        <source>Key Database Could Not Be Opened</source>
        <translation>無法開啟金鑰資料庫</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/OpenPGPEnvGuard.cpp" line="81"/>
        <source>The key database was found but could not be loaded. It may be in use by another program, or its permissions may have changed. Details: %1</source>
        <translation>已找到金鑰資料庫但無法載入。它可能正被其他程式使用，或其權限已變更。詳細資訊：%1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/OpenPGPEnvGuard.cpp" line="93"/>
        <source>No Supported OpenPGP Engine Found</source>
        <translation>找不到支援的 OpenPGP 引擎</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/OpenPGPEnvGuard.cpp" line="95"/>
        <source>It seems that no supported OpenPGP engine is available. Please check your if GpgFrontend is properly installed and try again. Reason: %1</source>
        <translation>似乎沒有可用的 OpenPGP 引擎。請檢查 GpgFrontend 是否安裝正確並重試。原因：%1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GpgErrorMessageBox.cpp" line="41"/>
        <source>Operation completed successfully.</source>
        <translation>操作成功完成。</translation>
    </message>
    <message>
        <source>Operation Not Supported</source>
        <translation type="vanished">不支援此操作</translation>
    </message>
    <message>
        <source>The current OpenPGP engine does not support this operation. Please use a supported engine or upgrade the engine version.</source>
        <translation type="vanished">当前 OpenPGP 引擎不支持此操作。请使用受支持的引擎或升级引擎版本。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GpgErrorMessageBox.cpp" line="54"/>
        <source>Gpg Operation failed.</source>
        <translation>Gpg 操作失敗。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GpgErrorMessageBox.cpp" line="56"/>
        <source>Error code: %1</source>
        <translation>錯誤代碼：%1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GpgErrorMessageBox.cpp" line="59"/>
        <source>Source:  %1</source>
        <translation>來源：%1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GpgErrorMessageBox.cpp" line="62"/>
        <source>Description: %1</source>
        <translation>描述：%1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GpgErrorMessageBox.cpp" line="65"/>
        <source>Error Message: %1</source>
        <translation>錯誤訊息：%1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ImportKey.cpp" line="69"/>
        <source>Keyring files</source>
        <translation>金鑰環檔案</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ImportKey.cpp" line="78"/>
        <source>Cannot open this file. Please make sure that this is a regular file and it&apos;s readable.</source>
        <translation>無法開啟此檔案。請確保這是一個一般檔案且可讀取。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ImportKey.cpp" line="88"/>
        <source>The target file is too large for a keyring.</source>
        <translation>目標檔案對於金鑰環而言過大。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ImportKey.cpp" line="97"/>
        <source>File Open Failed</source>
        <translation>檔案開啟失敗</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ImportKey.cpp" line="98"/>
        <source>Failed to open file: </source>
        <translation>無法開啟檔案：</translation>
    </message>
    <message>
        <source>Processing</source>
        <translation type="vanished">處理中</translation>
    </message>
    <message>
        <source>Failed to execute command.</source>
        <translation type="vanished">執行指令失敗。</translation>
    </message>
    <message>
        <source>Succeed in executing command.</source>
        <translation type="vanished">成功執行指令。</translation>
    </message>
    <message>
        <source>Warning</source>
        <translation type="vanished">警告</translation>
    </message>
    <message>
        <source>Finished executing command.</source>
        <translation type="vanished">指令執行完成。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ShowKeyDetails.cpp" line="42"/>
        <source>Key Not Found.</source>
        <translation>找不到金鑰。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/MoveKeyToCard.cpp" line="163"/>
        <source>All Files</source>
        <translation>所有檔案</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ImportKey.cpp" line="127"/>
        <location filename="../../../../src/ui/function/ImportKey.cpp" line="204"/>
        <source>Import Keys</source>
        <translation>匯入金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ImportKey.cpp" line="129"/>
        <source>You&apos;ve dropped something on the key list.
GpgFrontend will now try to import key(s).</source>
        <translation>您將項目拖放到金鑰清單上。
GpgFrontend 現在會嘗試匯入金鑰。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ImportKey.cpp" line="134"/>
        <source>Ask before importing keys next time.</source>
        <translation>下次匯入金鑰前先詢問。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ImportKey.cpp" line="181"/>
        <source>Reading Keys</source>
        <translation>讀取金鑰中</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ImportKey.cpp" line="205"/>
        <source>These files were not imported: they are not readable files, or too large for a keyring.

%1</source>
        <translation>這些檔案未被匯入：它們不是可讀取的檔案，或對於金鑰環而言過大。

%1</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::ADSKsPicker</name>
    <message>
        <location filename="../../../../src/ui/dialog/ADSKsPicker.cpp" line="65"/>
        <source>Confirm</source>
        <translation>確認</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/ADSKsPicker.cpp" line="66"/>
        <source>Cancel</source>
        <translation>取消</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/ADSKsPicker.cpp" line="77"/>
        <source>No Subkeys Selected</source>
        <translation>未選擇子金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/ADSKsPicker.cpp" line="78"/>
        <source>Please select at least one Subkey.</source>
        <translation>請至少選擇一個子金鑰。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/ADSKsPicker.cpp" line="88"/>
        <source>Select ADSK(s)</source>
        <translation>選擇 ADSK</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/ADSKsPicker.cpp" line="93"/>
        <source>ADSK (Additional Decryption Subkey) allows others to encrypt data for you without having access to your private key. You are only allow to check subkeys with encryption capability.</source>
        <translation>ADSK（附加解密子金鑰）允許他人在無法存取您私密金鑰的情況下為您加密資料。您僅能勾選具備加密功能的子金鑰。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/ADSKsPicker.cpp" line="117"/>
        <source>ADSKs Picker</source>
        <translation>ADSK 選擇器</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/ADSKsPicker.cpp" line="137"/>
        <source>Key ID: %1 Reason: %2</source>
        <translation>金鑰 ID: %1 原因: %2</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/ADSKsPicker.cpp" line="149"/>
        <source>Unknown Error</source>
        <translation>未知錯誤</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/ADSKsPicker.cpp" line="150"/>
        <source>Caught unknown error while exporting the key.</source>
        <translation>匯出金鑰時發生未知錯誤。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/ADSKsPicker.cpp" line="167"/>
        <source>Failed</source>
        <translation>失敗</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/ADSKsPicker.cpp" line="168"/>
        <source>Partially Failed</source>
        <translation>部分失敗</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/ADSKsPicker.cpp" line="171"/>
        <source>Failed to add all selected subkeys.</source>
        <translation>未能新增所有選定的子金鑰。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/ADSKsPicker.cpp" line="172"/>
        <source>Some subkeys failed to be added as ADSKs.</source>
        <translation>部分子金鑰未能成功新增為 ADSK。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/ADSKsPicker.cpp" line="91"/>
        <source>Subkeys to add as ADSKs:</source>
        <translation>要新增為 ADSK 的子金鑰：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/ADSKsPicker.cpp" line="153"/>
        <source>Caught unknown error while adding the subkeys as ADSKs.</source>
        <translation>將子金鑰新增為 ADSK 時發生未知錯誤。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::AboutDialog</name>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="192"/>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="202"/>
        <source>About</source>
        <translation>關於</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="203"/>
        <source>Build Information</source>
        <translation>建置資訊</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="205"/>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="726"/>
        <source>Status</source>
        <translation>狀態</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="208"/>
        <source>Rust Engine</source>
        <translation>Rust 引擎</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="204"/>
        <source>Translators</source>
        <translation>翻譯人員</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::AboutStatusInfo</name>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutStatusInfo.cpp" line="41"/>
        <source>Memory</source>
        <translation>記憶體</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutStatusInfo.cpp" line="43"/>
        <source>Not written to this disk in the normal course of things.</source>
        <translation>在正常情況下不會寫入此磁碟。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutStatusInfo.cpp" line="50"/>
        <source>An encrypted folder</source>
        <translation>已加密的資料夾</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutStatusInfo.cpp" line="52"/>
        <source>Only this session can read it.</source>
        <translation>只有此工作階段可以讀取。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutStatusInfo.cpp" line="57"/>
        <source>An ordinary folder on this disk</source>
        <translation>此磁碟上的一般資料夾</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutStatusInfo.cpp" line="59"/>
        <source>Nothing here could hold it in memory or encrypt it.</source>
        <translation>這裡沒有任何東西可以將其保存在記憶體中或進行加密。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutStatusInfo.cpp" line="69"/>
        <source>Profile:</source>
        <translation>設定檔：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutStatusInfo.cpp" line="71"/>
        <source>Profile Type:</source>
        <translation>設定檔類型：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutStatusInfo.cpp" line="81"/>
        <source>The profile this computer starts on, in your user data folder.</source>
        <translation>此電腦啟動時使用的設定檔，位於您的使用者資料夾中。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutStatusInfo.cpp" line="92"/>
        <source>Kept beside the application, so it travels with it.</source>
        <translation>存放在應用程式旁，因此會隨之移動。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutStatusInfo.cpp" line="105"/>
        <source>Opened from a profile file</source>
        <translation>從設定檔檔案開啟</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutStatusInfo.cpp" line="109"/>
        <source>Temporary. It disappears when this window closes, and closing asks whether to save your changes back into the file.</source>
        <translation>暫時性。當此視窗關閉時即消失，關閉時會詢問是否將變更儲存回檔案。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutStatusInfo.cpp" line="120"/>
        <source>Temporary</source>
        <translation>暫時性</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutStatusInfo.cpp" line="122"/>
        <source>Not kept on this computer. Everything in it is destroyed when this window closes.</source>
        <translation>不保留在此電腦上。此視窗關閉時，其中的所有內容都會被銷毀。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutStatusInfo.cpp" line="131"/>
        <source>Kept on this computer</source>
        <translation>保留在此電腦上</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutStatusInfo.cpp" line="141"/>
        <source>System keychain</source>
        <translation>系統鑰匙圈</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutStatusInfo.cpp" line="145"/>
        <source>PIN at startup</source>
        <translation>啟動時輸入 PIN</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutStatusInfo.cpp" line="149"/>
        <source>No extra protection</source>
        <translation>無額外保護</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutStatusInfo.cpp" line="159"/>
        <source>This profile can leave this computer, so the system keychain is not offered: a key sealed with one computer&apos;s keychain cannot be opened on another.</source>
        <translation>此設定檔可離開此電腦，因此不提供系統鑰匙圈：以某台電腦的鑰匙圈密封的金鑰無法在另一台電腦上開啟。</translation>
    </message>
    <message>
        <source>Inside this profile</source>
        <translation type="vanished">在此設定檔內</translation>
    </message>
    <message>
        <source>This computer&apos;s GnuPG keyring</source>
        <translation type="vanished">此電腦的 GnuPG 金鑰環</translation>
    </message>
    <message>
        <source>The package carries none of its own.</source>
        <translation type="vanished">此套件不包含自己的任何內容。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::AdvancedTab</name>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="98"/>
        <source>Security</source>
        <translation>安全性</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="113"/>
        <source>wipe freed memory</source>
        <translation>釋放記憶體時清除內容</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="115"/>
        <source>also lock memory pages</source>
        <translation>同時鎖定記憶體頁面</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="117"/>
        <source>also rotate keys weekly</source>
        <translation>同時每週輪換金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="119"/>
        <source>no extra hardening</source>
        <translation>不額外強化</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="128"/>
        <source>How aggressively the application protects your secrets. Higher levels cost some performance.</source>
        <translation>應用程式保護秘密的積極程度。較高等級會犧牲部分效能。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="130"/>
        <source>Secure Level:</source>
        <translation>安全等級：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="136"/>
        <source>No extra protection (default)</source>
        <translation>無額外保護（預設）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="139"/>
        <source>System keychain</source>
        <translation>系統鑰匙圈</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="141"/>
        <source>PIN at startup</source>
        <translation>啟動時要求輸入 PIN</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="144"/>
        <source>How the application key file is protected on disk. The system keychain keeps a secret on this computer and never asks you for a password; a PIN is asked for each time the application starts.</source>
        <translation>應用程式金鑰檔案在磁碟上的保護方式。系統鑰匙圈會在此電腦保留機密，且從不詢問密碼；每次應用程式啟動時則會要求輸入 PIN。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="148"/>
        <source>Change PIN…</source>
        <translation>變更 PIN…</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="153"/>
        <source>Application Key Protection:</source>
        <translation>應用程式金鑰保護：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="156"/>
        <source>Weekly key rotation offers little protection while the application key itself is stored unprotected on disk. Consider using the system keychain or a PIN.</source>
        <translation>每週金鑰輪換提供的保護有限，因為應用程式金鑰本身以未受保護的方式儲存在磁碟上。請考慮使用系統鑰匙圈或PIN。</translation>
    </message>
    <message>
        <source>Verify signed libraries and binaries at startup</source>
        <translation type="vanished">啟動時驗證已簽署的函式庫和二進位檔案</translation>
    </message>
    <message>
        <source>Check that the shipped libraries and executables still match the signatures made at build time. The application refuses to start if the check fails.</source>
        <translation type="vanished">檢查隨附的函式庫和可執行檔是否仍與建置時產生的簽章相符。若檢查失敗，應用程式將拒絕啟動。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="164"/>
        <source>Diagnostics</source>
        <translation>診斷</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="171"/>
        <source>Trace</source>
        <translation>追蹤</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="172"/>
        <source>Debug</source>
        <translation>除錯</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="173"/>
        <source>Info</source>
        <translation>資訊</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="174"/>
        <source>Warning</source>
        <translation>警告</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="176"/>
        <source>Error</source>
        <translation>錯誤</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="178"/>
        <source>Fatal</source>
        <translation>致命</translation>
    </message>
    <message>
        <source>The least severe message that still gets written to the log. Debug is the most detailed and writes the most to disk.</source>
        <translation type="vanished">仍會寫入記錄檔的最低嚴重性訊息。除錯層級最詳細，寫入磁碟的資料量最多。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="180"/>
        <source>The least severe message that still gets written to the log. Trace is the most detailed and writes the most to disk; it adds detailed per-item output from modules that Debug leaves out.</source>
        <translation>仍會寫入日誌的最低嚴重度訊息。追蹤是最詳細的層級，寫入磁碟的資料量也最多；它會加入除錯層級未包含的各模組逐項詳細輸出。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="183"/>
        <source>Log Level:</source>
        <translation>記錄層級：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="187"/>
        <source> entries</source>
        <translation> 條目</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="189"/>
        <source>How many recent log messages are kept in memory for crash reports and the log viewer. Larger values use more memory.</source>
        <translation>保留在記憶體中供當機報告與紀錄檢視器使用的近期日誌訊息數量。數值越大，使用的記憶體越多。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="191"/>
        <source>Log Ring Buffer:</source>
        <translation>日誌環形緩衝區：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="194"/>
        <source>These settings are read once while the application starts, so a change only takes effect after a restart.</source>
        <translation>這些設定僅在應用程式啟動時讀取一次，因此變更需重新啟動後才會生效。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="200"/>
        <source>Some settings on this page are fixed by the ENV.ini file next to the application and cannot be changed here. Edit that file to change them.</source>
        <translation>此頁面上的部分設定由應用程式旁的 ENV.ini 檔案固定，無法在此處變更。請編輯該檔案以修改它們。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="249"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="517"/>
        <source>System Keychain Unavailable</source>
        <translation>系統鑰匙圈無法使用</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="250"/>
        <source>The system credential store could not be used, so the application key cannot be protected with it.</source>
        <translation>無法使用系統憑證儲存庫，因此無法用它來保護應用程式金鑰。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="253"/>
        <source>On Linux this needs a running secret service, such as GNOME Keyring or KWallet, and it must be unlocked.</source>
        <translation>在 Linux 上，這需要一個正在執行的秘密服務，例如 GNOME Keyring 或 KWallet，且必須已解鎖。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="283"/>
        <source>Turn Off Weekly Key Rotation?</source>
        <translation>關閉每週金鑰輪換？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="284"/>
        <source>At the %1 level the application saves your data with a key that changes every week. Choosing a lower level stops loading those keys, so anything saved while this level was on can no longer be read and is deleted after a short grace period.</source>
        <translation>在 %1 層級，應用程式使用每週更換的金鑰來儲存您的資料。選擇較低層級將停止載入這些金鑰，因此在此層級啟用時儲存的任何內容都將無法再讀取，並在短暫的寬限期後被刪除。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="290"/>
        <source>Lower the level anyway?</source>
        <translation>仍然要降低層級嗎？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="316"/>
        <source>Fixed by ENV.ini and cannot be changed here.</source>
        <translation>由 ENV.ini 固定，無法在此處變更。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="388"/>
        <source>This profile was opened from a file, and the passphrase that opens that file also protects its key. To change it, export the profile again with a new passphrase.</source>
        <translation>此設定檔是從檔案開啟的，開啟該檔案的通關片語也保護其金鑰。若要變更，請使用新的通關片語重新匯出設定檔。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="403"/>
        <source>This is a temporary profile. Its key is held in memory only and is destroyed when the window closes, so there is nothing to protect.</source>
        <translation>這是臨時設定檔。其金鑰僅儲存在記憶體中，並會在視窗關閉時銷毀，因此沒有需要保護的內容。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="418"/>
        <source>Not available for a profile file: the file is meant to be opened on another computer, possibly running another operating system, where a secret stored in this computer&apos;s credential store cannot be read. Use a PIN, or no protection.</source>
        <translation>不適用於設定檔檔案：該檔案旨在於另一台電腦（可能執行不同的作業系統）上開啟，而儲存在此電腦憑證儲存庫中的機密無法被讀取。請使用 PIN 或無保護。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="423"/>
        <source>Not available in portable mode: a portable installation must not depend on secrets stored on one particular computer.</source>
        <translation>在可攜式模式下無法使用：可攜式安裝不得依賴儲存在特定電腦上的機密資訊。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="431"/>
        <source>No system credential store is available on this computer. On Linux this needs a running secret service, such as GNOME Keyring or KWallet, and the libsecret client library (libsecret-1-0 on Debian and Ubuntu, libsecret on Fedora).</source>
        <translation>此電腦上沒有可用的系統憑證儲存庫。在Linux上需要執行中的秘密服務（例如GNOME Keyring或KWallet）以及libsecret客戶端函式庫（在Debian和Ubuntu上為libsecret-1-0，在Fedora上為libsecret）。</translation>
    </message>
    <message>
        <source>No system credential store is available on this computer. On Linux this needs a running secret service, such as GNOME Keyring or KWallet.</source>
        <translation type="vanished">此電腦上沒有可用的系統憑證儲存庫。在Linux上需要執行中的秘密服務，例如GNOME Keyring或KWallet。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="518"/>
        <source>The application key could not be protected with the system keychain, so it has been left exactly as it was.</source>
        <translation>應用程式金鑰無法透過系統鑰匙圈保護，因此保持原樣。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="522"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="572"/>
        <source>Application Key Error</source>
        <translation>應用程式金鑰錯誤</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="523"/>
        <source>The application key could not be re-protected: %1.</source>
        <translation>無法重新保護應用程式金鑰：%1。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="526"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="574"/>
        <source>It has been left exactly as it was, so nothing has been lost.</source>
        <translation>它已保持原樣，因此沒有遺失任何內容。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="555"/>
        <source>The current PIN is not correct.</source>
        <translation>目前的PIN不正確。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="566"/>
        <source>PIN Changed</source>
        <translation>PIN已變更</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="567"/>
        <source>The application PIN has been changed.</source>
        <translation>應用程式PIN已變更。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="573"/>
        <source>The PIN could not be changed: %1.</source>
        <translation>無法變更PIN：%1。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="182"/>
        <source>Some settings on this page are fixed by this profile&apos;s deployment overrides, kept in its profile.json, and cannot be changed here. Edit that file to change them.</source>
        <translation>此頁面上的部分設定由此設定檔的部署覆寫固定，保存在其 profile.json 中，無法在此處變更。請編輯該檔案以修改它們。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="270"/>
        <source>Fixed by this profile&apos;s profile.json and cannot be changed here.</source>
        <translation>由此設定檔的 profile.json 固定，無法在此處變更。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::AppKeyPinDialog</name>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="62"/>
        <source>Unlock Application Key</source>
        <translation>解鎖應用程式金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="65"/>
        <source>Change Application PIN</source>
        <translation>變更應用程式 PIN</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="68"/>
        <source>Set an Application PIN</source>
        <translation>設定應用程式 PIN</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="74"/>
        <source>This PIN encrypts the application key on disk. You will be asked for it every time the application starts.</source>
        <translation>此 PIN 會加密磁碟上的應用程式金鑰。每次應用程式啟動時都會要求您輸入。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="77"/>
        <source>This application&apos;s key is protected by a PIN. Enter it to continue.</source>
        <translation>此應用程式的金鑰受 PIN 保護。請輸入以繼續。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="82"/>
        <source>Current PIN</source>
        <translation>目前的 PIN</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="83"/>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="86"/>
        <source>PIN</source>
        <translation>PIN</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="85"/>
        <source>New PIN</source>
        <translation>新的 PIN</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="87"/>
        <source>Confirm</source>
        <translation>確認</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="88"/>
        <source>Show PIN</source>
        <translation>顯示 PIN</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="89"/>
        <source>Strength</source>
        <translation>強度</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="112"/>
        <source>If you forget this PIN, everything the application has encrypted becomes permanently unreadable. There is no recovery.</source>
        <translation>如果您忘記此 PIN，應用程式加密的所有內容將永久無法讀取。無法復原。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="106"/>
        <source>This PIN cannot be recovered if it is lost.</source>
        <translation>此 PIN 一旦遺失便無法復原。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="104"/>
        <source>Use at least %1 characters.</source>
        <translation>至少使用 %1 個字元。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="92"/>
        <source>Unlock</source>
        <translation>解鎖</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="93"/>
        <source>OK</source>
        <translation>確定</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="99"/>
        <source>Quit</source>
        <translation>退出</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/AppKeyPinDialog.cpp" line="122"/>
        <source>Forgot PIN? Reset…</source>
        <translation>忘記 PIN？重設…</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="118"/>
        <source>The PIN must be at least %1 characters.</source>
        <translation>PIN 至少必須包含 %1 個字元。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="119"/>
        <source>The two PINs do not match.</source>
        <translation>兩個 PIN 不符。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::AppearanceTab</name>
    <message>
        <source>General</source>
        <translation type="vanished">一般</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAppearance.cpp" line="149"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsAppearance.cpp" line="150"/>
        <source>Theme</source>
        <translation>主題</translation>
    </message>
    <message>
        <source>Toolbar Icon</source>
        <translation type="vanished">工具列圖示</translation>
    </message>
    <message>
        <source>Size</source>
        <translation type="vanished">大小</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAppearance.cpp" line="155"/>
        <source>small</source>
        <translation>小</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAppearance.cpp" line="156"/>
        <source>medium</source>
        <translation>中</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAppearance.cpp" line="157"/>
        <source>large</source>
        <translation>大</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAppearance.cpp" line="164"/>
        <source>Actions</source>
        <translation>動作</translation>
    </message>
    <message>
        <source>IM actions turn the text into one compact line that is safe to paste into an instant messenger.</source>
        <translation type="vanished">IM 動作會將文字轉換成一行緊湊的內容，方便貼到即時通訊軟體中。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAppearance.cpp" line="187"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsAppearance.cpp" line="199"/>
        <source>Font Family</source>
        <translation>字型家族</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAppearance.cpp" line="189"/>
        <source>Tab Size</source>
        <translation>索引標籤大小</translation>
    </message>
    <message>
        <source>Text Direction</source>
        <translation type="vanished">文字方向</translation>
    </message>
    <message>
        <source>Automatic</source>
        <translation type="vanished">自動</translation>
    </message>
    <message>
        <source>Left-to-Right</source>
        <translation type="vanished">從左到右</translation>
    </message>
    <message>
        <source>Right-to-Left</source>
        <translation type="vanished">從右到左</translation>
    </message>
    <message>
        <source>Which way the message text runs. Automatic follows the first letter of the text, so a message written in Arabic, Hebrew or Persian reads from the right on its own. Applies to the editor tabs and to the status panel.</source>
        <translation type="vanished">訊息文字的排列方向。自動模式會根據文字的第一個字母決定方向，因此以阿拉伯文、希伯來文或波斯文撰寫的訊息會自動從右側閱讀。此設定適用於編輯器分頁與狀態面板。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAppearance.cpp" line="191"/>
        <source>Show all fonts</source>
        <translation>顯示所有字型</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAppearance.cpp" line="193"/>
        <source>Also offer proportional fonts for both surfaces below. They line up best with a monospaced one, but scripts such as Arabic are only shaped correctly by a font that covers them, and the monospaced font shipped with GpgFrontend covers Latin, Greek and Cyrillic only.</source>
        <translation>同時為以下兩個介面提供比例字型。雖然等寬字型最適合對齊，但某些文字系統（如阿拉伯文）需要支援該文字系統的字型才能正確顯示。GpgFrontend 隨附的等寬字型僅涵蓋拉丁文、希臘文與西里爾文。</translation>
    </message>
    <message>
        <source>Also offer proportional fonts for both surfaces below. They line up best with a monospaced one, but scripts such as Arabic are only shaped correctly by a font that covers them.</source>
        <translation type="vanished">下面兩處也提供比例字型。等寬字型的對齊效果最好，但阿拉伯文等文字只有使用涵蓋該文字的字型才能正確顯示。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAppearance.cpp" line="198"/>
        <source>Status Panel</source>
        <translation>狀態面板</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAppearance.cpp" line="160"/>
        <source>just text</source>
        <translation>僅文字</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAppearance.cpp" line="152"/>
        <source>Toolbar</source>
        <translation>工具列</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAppearance.cpp" line="154"/>
        <source>Icon Size</source>
        <translation>圖示大小</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAppearance.cpp" line="159"/>
        <source>Icon Style</source>
        <translation>圖示樣式</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAppearance.cpp" line="161"/>
        <source>just icons</source>
        <translation>僅圖示</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAppearance.cpp" line="162"/>
        <source>text and icons</source>
        <translation>文字與圖示</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAppearance.cpp" line="168"/>
        <source>On click</source>
        <translation>點擊時</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAppearance.cpp" line="170"/>
        <source>What a click on the Encrypt and Decrypt toolbar buttons does. The other ticked actions of the row stay in the list shown on right-click.</source>
        <translation>說明點擊「加密」與「解密」工具列按鈕時執行的動作。同一列中其他已勾選的動作仍會保留在右鍵顯示的清單中。</translation>
    </message>
    <message>
        <source>Style</source>
        <translation type="vanished">樣式</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAppearance.cpp" line="188"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsAppearance.cpp" line="200"/>
        <source>Font Size</source>
        <translation>字型大小</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAppearance.cpp" line="186"/>
        <source>Text Editor</source>
        <translation>文字編輯器</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::BuildInfoTab</name>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="349"/>
        <source>GpgFrontend:</source>
        <translation>GpgFrontend:</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="350"/>
        <source>Qt:</source>
        <translation>Qt:</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="351"/>
        <source>GPGME:</source>
        <translation>GPGME:</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="352"/>
        <source>Assuan:</source>
        <translation>Assuan:</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="353"/>
        <source>Libarchive:</source>
        <translation>Libarchive:</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="354"/>
        <source>OpenSSL:</source>
        <translation>OpenSSL:</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="355"/>
        <source>Sodium:</source>
        <translation>Sodium:</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="356"/>
        <source>Git Branch:</source>
        <translation>Git 分支:</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="357"/>
        <source>Git Commit:</source>
        <translation>Git 提交:</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="358"/>
        <source>Built at:</source>
        <translation>建置於:</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="362"/>
        <source>Copy Build Information</source>
        <translation>複製建置資訊</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="369"/>
        <source>Build Information</source>
        <translation>建置資訊</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::ChoosePage</name>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="406"/>
        <source>Choose a guide</source>
        <translation>選擇指南</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="407"/>
        <source>Pick a topic if you want to learn the basics first.</source>
        <translation>若想先了解基礎知識，請選擇一個主題。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="409"/>
        <source>Generate a new Key Pair</source>
        <translation>產生新的金鑰對</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="410"/>
        <source>Learn how to create your own key pairs.</source>
        <translation>了解如何建立您自己的金鑰對。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="413"/>
        <source>Text operations</source>
        <translation>文字操作</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="414"/>
        <source>Learn how to encrypt, decrypt, sign, and verify text messages.</source>
        <translation>了解如何加密、解密、簽章及驗證文字訊息。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="417"/>
        <source>File operations</source>
        <translation>檔案操作</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="418"/>
        <source>Learn how to encrypt, decrypt, sign, and verify files securely.</source>
        <translation>了解如何安全地加密、解密、簽章及驗證檔案。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="421"/>
        <source>View key pair information</source>
        <translation>檢視金鑰對資訊</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="422"/>
        <source>Learn how to inspect key details, user IDs, fingerprints, and key capabilities.</source>
        <translation>了解如何查看金鑰詳細資訊、使用者 ID、指紋及金鑰功能。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="426"/>
        <source>You can also skip these guides and start using GpgFrontend directly.</source>
        <translation>您也可以跳過這些指南，直接開始使用 GpgFrontend。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="418"/>
        <source>Pick a topic to learn the basics first.</source>
        <translation>請先選擇主題以了解基礎知識。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="420"/>
        <source>Generate Your First Key Pair</source>
        <translation>產生您的第一組金鑰對</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="421"/>
        <source>Make the key you need to encrypt and sign.</source>
        <translation>建立加密與簽署所需的金鑰。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="424"/>
        <source>Encrypting Files</source>
        <translation>加密檔案</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="425"/>
        <source>Encrypt, decrypt, sign and check files and folders.</source>
        <translation>加密、解密、簽署並驗證檔案與資料夾。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="427"/>
        <source>Encrypting Text Messages</source>
        <translation>加密文字訊息</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="428"/>
        <source>Encrypt, decrypt, sign and check text.</source>
        <translation>加密、解密、簽署並驗證文字。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="431"/>
        <source>Import/Export Keys</source>
        <translation>匯入/匯出金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="432"/>
        <source>Share your public key, and back up your keys.</source>
        <translation>分享您的公鑰，並備份您的金鑰。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="435"/>
        <source>Using Smart Cards (YubiKey, etc.)</source>
        <translation>使用智慧卡（YubiKey 等）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="436"/>
        <source>Keep your private key on a hardware card.</source>
        <translation>將私鑰保存在硬體卡片上。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="439"/>
        <source>You can skip this page.</source>
        <translation>您可以略過此頁面。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::ConclusionPage</name>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="468"/>
        <source>Ready to use</source>
        <translation>準備就緒</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="470"/>
        <source>GpgFrontend is ready. You can adjust these options before finishing.</source>
        <translation>GpgFrontend 已準備就緒。您可以在完成前調整這些選項。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="474"/>
        <source>Contact and feedback</source>
        <translation>聯繫與回饋</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="475"/>
        <source>Report issues, ask questions, or send feedback to help improve GpgFrontend.</source>
        <translation>回報問題、提出疑問或發送回饋以協助改進 GpgFrontend。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="479"/>
        <source>Submit an issue on GitHub</source>
        <translation>在 GitHub 上提交問題</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="480"/>
        <source>Use GitHub issues if you want to report a bug or track a technical problem.</source>
        <translation>如果您想回報錯誤或追蹤技術問題，請使用 GitHub Issues。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="485"/>
        <source>Don&apos;t show this setup wizard again</source>
        <translation>不再顯示此設定精靈</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="484"/>
        <source>Check for updates automatically, once a day</source>
        <translation>每天自動檢查更新一次</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="482"/>
        <source>GpgFrontend is ready. You can change these options before you finish.</source>
        <translation>GpgFrontend 已準備就緒。您可以在完成前變更這些選項。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::CopyableLabel</name>
    <message>
        <location filename="../../../../src/ui/widgets/CopyableLabel.cpp" line="56"/>
        <source>Click to copy</source>
        <translation>點擊複製</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/CopyableLabel.cpp" line="79"/>
        <source>Copied to clipboard</source>
        <translation>已複製到剪貼簿</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::DocViewerDialog</name>
    <message>
        <location filename="../../../../src/ui/dialog/DocViewerDialog.cpp" line="93"/>
        <source>Document Preview</source>
        <translation>文件預覽</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/DocViewerDialog.cpp" line="94"/>
        <source>Document Preview — %1</source>
        <translation>文件預覽 — %1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/DocViewerDialog.cpp" line="125"/>
        <source>Zoom out</source>
        <translation>縮小</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/DocViewerDialog.cpp" line="128"/>
        <source>Zoom in</source>
        <translation>放大</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/DocViewerDialog.cpp" line="131"/>
        <source>Fit to window</source>
        <translation>適合視窗</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/DocViewerDialog.cpp" line="134"/>
        <source>Actual size (100%)</source>
        <translation>實際大小 (100%)</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::EditorEmptyView</name>
    <message>
        <location filename="../../../../src/ui/widgets/EditorEmptyView.cpp" line="153"/>
        <source>No open documents</source>
        <translation>沒有開啟的文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/EditorEmptyView.cpp" line="160"/>
        <source>Start a new document or open one.</source>
        <translation>建立新文件或開啟現有文件。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/EditorEmptyView.cpp" line="205"/>
        <source>New Text</source>
        <translation>新增文字</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/EditorEmptyView.cpp" line="223"/>
        <source>Open File...</source>
        <translation>開啟檔案...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/EditorEmptyView.cpp" line="224"/>
        <source>Open a file in a tab</source>
        <translation>在分頁中開啟檔案</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::EditorTabBar</name>
    <message>
        <location filename="../../../../src/ui/widgets/EditorTabBar.cpp" line="140"/>
        <source>Close</source>
        <translation>關閉</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::EncryptBlockReason</name>
    <message>
        <location filename="../../../../src/ui/main_window/EncryptBlockReason.cpp" line="73"/>
        <source>The key of %1 is DSA or RSA under 2048 bits, which this engine refuses to use (RFC 9580).</source>
        <translation>%1 的金鑰為 2048 位元以下的 DSA 或 RSA，此引擎拒絕使用（RFC 9580）。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/EncryptBlockReason.cpp" line="87"/>
        <source>The encryption subkey of %1 is ElGamal or Brainpool, which this engine cannot encrypt to.</source>
        <translation>%1 的加密子金鑰為 ElGamal 或 Brainpool，此引擎無法對其加密。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/EncryptBlockReason.cpp" line="103"/>
        <source>The key group %1 holds a key that is missing or cannot be encrypted to.</source>
        <translation>金鑰群組 %1 含有遺失或無法對其加密的金鑰。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/EncryptBlockReason.cpp" line="111"/>
        <source>The key of %1 has been revoked.</source>
        <translation>%1 的金鑰已被吊銷。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/EncryptBlockReason.cpp" line="117"/>
        <source>The key of %1 expired on %2.</source>
        <translation>%1 的金鑰已於 %2 過期。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/EncryptBlockReason.cpp" line="136"/>
        <source>The key of %1 has no subkey that can encrypt.</source>
        <translation>%1 的金鑰沒有可用於加密的子金鑰。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/EncryptBlockReason.cpp" line="145"/>
        <source>The encryption subkey of %1 expired on %2.</source>
        <translation>%1 的加密子金鑰已於 %2 過期。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/EncryptBlockReason.cpp" line="151"/>
        <source>The encryption subkey of %1 has been revoked or disabled.</source>
        <translation>%1 的加密子金鑰已被吊銷或停用。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::EncryptionKeysPicker</name>
    <message>
        <location filename="../../../../src/ui/dialog/KeysPicker.cpp" line="171"/>
        <source>Select Encryption Key(s)</source>
        <translation>選擇加密金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeysPicker.cpp" line="172"/>
        <source>Choose Encryption Key(s) or Subkey(s)</source>
        <translation>選擇加密金鑰或子金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeysPicker.cpp" line="173"/>
        <source>Select the recipient key(s) or specific encryption subkey(s) to use for this operation. Expand a key to choose a particular subkey.</source>
        <translation>選擇用於此操作的收件者金鑰或特定加密子金鑰。展開金鑰以選擇特定子金鑰。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeysPicker.cpp" line="176"/>
        <source>Confirm</source>
        <translation>確認</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeysPicker.cpp" line="176"/>
        <source>Cancel</source>
        <translation>取消</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeysPicker.cpp" line="176"/>
        <source>No Key Selected</source>
        <translation>未選擇金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeysPicker.cpp" line="177"/>
        <source>Please select at least one encryption key or subkey.</source>
        <translation>請至少選擇一個加密金鑰或子金鑰。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::ExpiryPicker</name>
    <message>
        <location filename="../../../../src/ui/widgets/ExpiryPicker.cpp" line="47"/>
        <source>Custom date</source>
        <translation>自訂日期</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::ExportKey</name>
    <message>
        <location filename="../../../../src/ui/function/ExportKey.cpp" line="116"/>
        <source>Unknown Error</source>
        <translation>未知錯誤</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ExportKey.cpp" line="117"/>
        <source>Caught unknown error while exporting the key.</source>
        <translation>匯出金鑰時發生未知錯誤。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ExportKey.cpp" line="135"/>
        <source>Export Key To File</source>
        <translation>匯出金鑰至檔案</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ExportKey.cpp" line="136"/>
        <source>Key Files</source>
        <translation>金鑰檔案</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ExportKey.cpp" line="142"/>
        <source>Export Error</source>
        <translation>匯出錯誤</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ExportKey.cpp" line="143"/>
        <source>Couldn&apos;t open %1 for writing</source>
        <translation>無法開啟 %1 進行寫入</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ExportKey.cpp" line="148"/>
        <source>Export Successful</source>
        <translation>匯出成功</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ExportKey.cpp" line="149"/>
        <source>The key has been successfully exported to %1.</source>
        <translation>金鑰已成功匯出至 %1。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ExportKey.cpp" line="163"/>
        <location filename="../../../../src/ui/function/ExportKey.cpp" line="185"/>
        <source>WARNING: You are about to export your</source>
        <translation>警告：您即將匯出您的</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ExportKey.cpp" line="164"/>
        <location filename="../../../../src/ui/function/ExportKey.cpp" line="186"/>
        <source>PRIVATE KEY</source>
        <translation>私鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ExportKey.cpp" line="165"/>
        <source>This is NOT your Public Key, so &lt;b&gt;DO NOT&lt;/b&gt; share it with anyone.</source>
        <translation>這不是您的公鑰，所以&lt;b&gt;請勿&lt;/b&gt;與任何人分享。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ExportKey.cpp" line="168"/>
        <source>You are exporting a &lt;b&gt;minimum size&lt;/b&gt; private key, which removes all signatures except for the latest self-signatures.</source>
        <translation>您正在匯出一個&lt;b&gt;最小尺寸&lt;/b&gt;的私鑰，這會移除除了最新自我簽章以外的所有簽章。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ExportKey.cpp" line="170"/>
        <source>Do you &lt;b&gt;REALLY&lt;/b&gt; want to proceed?</source>
        <translation>您&lt;b&gt;真的&lt;/b&gt;要繼續嗎？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ExportKey.cpp" line="173"/>
        <source>Exporting Short Private Key</source>
        <translation>匯出最小私鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ExportKey.cpp" line="187"/>
        <source>This operation will export your &lt;b&gt;private key&lt;/b&gt;, including both the main key and all subkeys, into an external file. This key is extremely sensitive, and anyone with access to it can impersonate you. DO NOT share this file with anyone!</source>
        <translation>此操作會將您的&lt;b&gt;私鑰&lt;/b&gt;（包含主金鑰與所有子金鑰）匯出至外部檔案。此金鑰極度敏感，任何人取得後即可冒充您的身分。請勿將此檔案分享給任何人！</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ExportKey.cpp" line="193"/>
        <source>Are you &lt;b&gt;ABSOLUTELY SURE&lt;/b&gt; you want to proceed?</source>
        <translation>您&lt;b&gt;百分之百確定&lt;/b&gt;要繼續嗎？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ExportKey.cpp" line="195"/>
        <source>Exporting Private Key</source>
        <translation>匯出私鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ExportKey.cpp" line="172"/>
        <source>Nothing was exported, so no file was saved. The key may have no part that could be exported this way.</source>
        <translation>未匯出任何內容，因此未儲存檔案。此金鑰可能沒有可用這種方式匯出的部分。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::ExportKeyPackageDialog</name>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="78"/>
        <source>Export key package</source>
        <translation>匯出金鑰套件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="133"/>
        <source>Check which keys go into the package, and whether their private keys go with them.</source>
        <translation>檢查哪些金鑰會放入套件，以及是否一併包含其私鑰。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="149"/>
        <source>Only export keys with a private key</source>
        <translation>僅匯出含有私鑰的金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="155"/>
        <source>Include private keys</source>
        <translation>包含私鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="165"/>
        <source>Private keys let anyone who has this package, its key file and the PIN decrypt your messages and sign as you.</source>
        <translation>私鑰會讓任何持有此套件、其金鑰檔案與 PIN 的人得以解密您的訊息，並以您的名義簽署。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="194"/>
        <source>Keys to export</source>
        <translation>要匯出的金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="227"/>
        <source>Name the package and choose where to save it. Its key file is saved beside it unless you choose another place, such as a separate drive.</source>
        <translation>為套件命名並選擇儲存位置。除非您選擇其他位置（例如另一個磁碟機），否則其金鑰檔案會與套件儲存在同一位置。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="237"/>
        <source>Package name</source>
        <translation>套件名稱</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="245"/>
        <source>Generate name</source>
        <translation>產生名稱</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="247"/>
        <source>Generate a package name</source>
        <translation>產生套件名稱</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="263"/>
        <source>No location chosen yet</source>
        <translation>尚未選擇位置</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="265"/>
        <source>Browse...</source>
        <translation>瀏覽...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="272"/>
        <source>Save to</source>
        <translation>儲存至</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="272"/>
        <source>Choose where to save the key package</source>
        <translation>選擇金鑰套件的儲存位置</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="274"/>
        <source>Key file</source>
        <translation>金鑰檔案</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="274"/>
        <source>Choose where to save the key file</source>
        <translation>選擇金鑰檔案的儲存位置</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="281"/>
        <source>Keep next to the package</source>
        <translation>與套件放在一起</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="338"/>
        <source>Choose a PIN to protect the key file. Importing needs the package, the key file and this PIN, and the PIN cannot be recovered.</source>
        <translation>選擇 PIN 以保護金鑰檔案。匯入時需要金鑰套件、金鑰檔案和此 PIN，且 PIN 無法復原。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="357"/>
        <source>PIN to protect the key file</source>
        <translation>保護金鑰檔案的 PIN</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="469"/>
        <source>Save Key File</source>
        <translation>儲存金鑰檔案</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="470"/>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="512"/>
        <source>All Files</source>
        <translation>所有檔案</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="509"/>
        <source>Export Key Package</source>
        <translation>匯出金鑰套件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="512"/>
        <source>Key Package</source>
        <translation>金鑰套件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="542"/>
        <source>Saved beside the package.</source>
        <translation>儲存在套件旁。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="543"/>
        <source>Saved in a place of its own.</source>
        <translation>儲存在獨立位置。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="573"/>
        <source>Replace File?</source>
        <translation>取代檔案？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="574"/>
        <source>%1 already exists. Do you want to replace it?</source>
        <translation>%1 已存在。您要取代它嗎？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="608"/>
        <source>Exporting</source>
        <translation>匯出中</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="631"/>
        <source>Export Failed</source>
        <translation>匯出失敗</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="632"/>
        <source>The key package could not be written.</source>
        <translation>無法寫入金鑰套件。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="635"/>
        <source>Check that both folders still exist and can be written to, then try again. Your choices are kept.</source>
        <translation>請確認這兩個資料夾仍然存在且可寫入，然後再試一次。您的選擇已保留。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="650"/>
        <source>Key Package Exported</source>
        <translation>金鑰套件已匯出</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="651"/>
        <source>The key package and its key file have been saved.</source>
        <translation>金鑰套件及其金鑰檔案已儲存。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="653"/>
        <source>Keep the key file and the PIN apart from the package, and delete both files once the transfer is done.</source>
        <translation>請將金鑰檔案與 PIN 和金鑰套件分開存放，並在傳輸完成後刪除這兩個檔案。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="655"/>
        <source>Done</source>
        <translation>完成</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="656"/>
        <source>Show in Folder</source>
        <translation>在資料夾中顯示</translation>
    </message>
    <message>
        <source>Export Key Package Passphrase</source>
        <translation type="vanished">匯出金鑰套件通行片語</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="470"/>
        <source>Key File</source>
        <translation>金鑰檔案</translation>
    </message>
    <message>
        <source>Error</source>
        <translation type="vanished">錯誤</translation>
    </message>
    <message>
        <source>Forbidden</source>
        <translation type="vanished">禁止</translation>
    </message>
    <message>
        <source>Please select an output path before exporting.</source>
        <translation type="vanished">匯出前請先選擇輸出路徑。</translation>
    </message>
    <message>
        <source>Please generate a password to protect your key before exporting, it is very important. Don&apos;t forget to back up your password in a safe place.</source>
        <translation type="vanished">匯出前請產生一組密碼以保護您的金鑰，這非常重要。請務必將您的密碼備份在安全的地方。</translation>
    </message>
    <message>
        <source>No key is suitable to export.</source>
        <translation type="vanished">沒有適合匯出的金鑰。</translation>
    </message>
    <message>
        <source>Enter PIN</source>
        <translation type="vanished">輸入 PIN 碼</translation>
    </message>
    <message>
        <source>Please enter PIN to protect the Key:</source>
        <translation type="vanished">請輸入 PIN 碼以保護金鑰：</translation>
    </message>
    <message>
        <source>Generating</source>
        <translation type="vanished">產生中</translation>
    </message>
    <message>
        <source>Success</source>
        <translation type="vanished">成功</translation>
    </message>
    <message>
        <source>But the key file cannot be leaked under any circumstances. Please delete the Key Package and key file as soon as possible after completing the transfer operation.</source>
        <translation type="vanished">但金鑰檔案在任何情況下皆不得外洩。請在完成傳輸操作後，儘速刪除金鑰套件與金鑰檔案。</translation>
    </message>
    <message>
        <source>The Key Package has been successfully generated and has been protected by encryption algorithms(AES-256-GCM). You can safely transfer your Key Package.</source>
        <translation type="vanished">金鑰套件已成功產生，並已透過加密演算法 (AES-256-GCM) 進行保護。您可以安全地傳輸您的金鑰套件。</translation>
    </message>
    <message>
        <source>Key Package Name</source>
        <translation type="vanished">金鑰套件名稱</translation>
    </message>
    <message>
        <source>Output Path</source>
        <translation type="vanished">輸出路徑</translation>
    </message>
    <message>
        <source>Passphrase</source>
        <translation type="vanished">通行片語</translation>
    </message>
    <message>
        <source>Tips: You can use Key Package to safely and conveniently transfer your public and private keys between devices.</source>
        <translation type="vanished">提示：您可以使用金鑰套件在裝置間安全且方便地傳輸您的公開金鑰與私密金鑰。</translation>
    </message>
    <message>
        <source>Generate and Save Passphrase</source>
        <translation type="vanished">產生並儲存通行片語</translation>
    </message>
    <message>
        <source>Generate Key Package Name</source>
        <translation type="vanished">產生金鑰套件名稱</translation>
    </message>
    <message>
        <source>Select Output Path</source>
        <translation type="vanished">選擇輸出路徑</translation>
    </message>
    <message>
        <source>Include secret key (Think twice before acting)</source>
        <translation type="vanished">包含秘密金鑰（請三思而後行）</translation>
    </message>
    <message>
        <source>Exclude keys that do not have a private key</source>
        <translation type="vanished">排除沒有私密金鑰的金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="88"/>
        <source>Export As Key Package</source>
        <translation>匯出為金鑰套件</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::FileOperaOutcome</name>
    <message>
        <location filename="../../../../src/ui/main_window/FileOperaOutcome.cpp" line="49"/>
        <source>The staged output to save was missing.</source>
        <translation>要儲存的暫存輸出遺失。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/FileOperaOutcome.cpp" line="53"/>
        <source>The existing file could not be moved aside to be replaced.</source>
        <translation>無法將現有檔案移開以進行取代。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/FileOperaOutcome.cpp" line="58"/>
        <source>The output could not be moved into place.</source>
        <translation>無法將輸出移至正確位置。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/FileOperaOutcome.cpp" line="66"/>
        <source>The staged output could not be removed.</source>
        <translation>無法移除暫存輸出。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/FileOperaOutcome.cpp" line="106"/>
        <source>The output could not be moved into place, and the file it was to replace could not be put back. That file is kept in the same folder under a hidden name: its own name with a dot before it, and &quot;.gpgfrontend.backup.&quot; and a random suffix after it.</source>
        <translation>無法將輸出移至正確位置，且原本要取代的檔案也無法放回。該檔案會以隱藏名稱保留在同一資料夾中：在其原檔名前加上一個點，並在後面接上「.gpgfrontend.backup.」與隨機後綴。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::FilePage</name>
    <message>
        <source>Show Hidden Files</source>
        <translation type="vanished">顯示隱藏檔案</translation>
    </message>
    <message>
        <source>Show System Files</source>
        <translation type="vanished">顯示系統檔案</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePage.cpp" line="165"/>
        <source>Use ASCII Armor</source>
        <translation>使用 ASCII 封裝</translation>
    </message>
    <message>
        <source>Use ASCII armored output for file operations.</source>
        <translation type="vanished">在檔案操作中使用 ASCII 封裝輸出。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePage.cpp" line="109"/>
        <source>New Folder</source>
        <translation>新增資料夾</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePage.cpp" line="110"/>
        <source>Create a new folder in the current folder.</source>
        <translation>在目前資料夾中建立新資料夾。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePage.cpp" line="116"/>
        <source>New Empty File</source>
        <translation>新增空白檔案</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePage.cpp" line="117"/>
        <source>Create an empty file in the current folder.</source>
        <translation>在目前資料夾中建立空白檔案。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePage.cpp" line="130"/>
        <source>Show</source>
        <translation>顯示</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePage.cpp" line="132"/>
        <source>Choose what the file list shows.</source>
        <translation>選擇檔案清單顯示的內容。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePage.cpp" line="135"/>
        <source>Hidden Files</source>
        <translation>隱藏檔案</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePage.cpp" line="138"/>
        <source>List files and folders whose name starts with a dot.</source>
        <translation>列出名稱以點號開頭的檔案與資料夾。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePage.cpp" line="143"/>
        <source>System Files</source>
        <translation>系統檔案</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePage.cpp" line="146"/>
        <source>List system files such as devices and sockets.</source>
        <translation>列出裝置與通訊端等系統檔案。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePage.cpp" line="151"/>
        <source>Type Column</source>
        <translation>類型欄</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePage.cpp" line="153"/>
        <source>Show the file type as its own column.</source>
        <translation>將檔案類型顯示為獨立欄位。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePage.cpp" line="167"/>
        <source>Write the result of encrypting or signing as printable text (.asc) instead of binary.</source>
        <translation>將加密或簽署的結果輸出為可列印文字 (.asc) 而非二進位格式。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePage.cpp" line="207"/>
        <source>Batch mode is enabled. No file is selected.</source>
        <translation>已啟用批次模式。未選取任何檔案。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePage.cpp" line="208"/>
        <location filename="../../../../src/ui/widgets/FilePage.cpp" line="227"/>
        <location filename="../../../../src/ui/widgets/FilePage.cpp" line="266"/>
        <source>Enable batch mode to select multiple files.</source>
        <translation>啟用批次模式以選取多個檔案。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePage.cpp" line="213"/>
        <source>%1 item(s) selected.</source>
        <translation>已選取 %1 個項目。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePage.cpp" line="226"/>
        <source>Batch mode is enabled. Multiple files can be selected.</source>
        <translation>已啟用批次模式。可以選取多個檔案。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePage.cpp" line="236"/>
        <source>Filter</source>
        <translation>篩選</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePage.cpp" line="238"/>
        <source>List only the files and folders whose name contains this text. The filter applies to the current folder and is cleared when you open another one.</source>
        <translation>僅列出名稱包含此文字的文件與資料夾。此篩選僅套用於目前資料夾，開啟其他資料夾時將清除。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePage.cpp" line="259"/>
        <source>Go to the parent folder (Backspace)</source>
        <translation>前往上層目錄 (Backspace)</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePage.cpp" line="260"/>
        <source>Read this folder from disk again</source>
        <translation>從磁碟重新讀取此資料夾</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePage.cpp" line="262"/>
        <source>Go to a mounted volume or removable drive</source>
        <translation>前往已掛載的磁碟區或卸除式磁碟機</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePage.cpp" line="264"/>
        <source>Create items and choose what the list shows</source>
        <translation>建立項目並選擇列表顯示內容</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePage.cpp" line="294"/>
        <source>Entries listed in this folder, and how many of them are selected. Entries hidden by the filter are not counted.</source>
        <translation>此資料夾中列出的項目，以及已選取的數量。被篩選器隱藏的項目不計入。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePage.cpp" line="297"/>
        <source>Space still available on the volume holding this folder.</source>
        <translation>此資料夾所在儲存裝置的剩餘空間。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePage.cpp" line="432"/>
        <source>Profile Workspace</source>
        <translation>設定檔工作區</translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/widgets/FilePage.cpp" line="480"/>
        <source>%n item(s)</source>
        <translation>
            <numerusform>%n 个项目</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePage.cpp" line="483"/>
        <source>%1 selected</source>
        <translation>%1 已選取</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePage.cpp" line="497"/>
        <source>%1 free</source>
        <translation>%1 可用空間</translation>
    </message>
    <message>
        <source>Type a folder path, e.g. ~/Documents</source>
        <translation type="vanished">輸入資料夾路徑，例如 ~/Documents</translation>
    </message>
    <message>
        <source>Go to Parent Directory</source>
        <translation type="vanished">前往上層目錄</translation>
    </message>
    <message>
        <source>Refresh</source>
        <translation type="vanished">重新整理</translation>
    </message>
    <message>
        <source>Create New Directory</source>
        <translation type="vanished">建立新目錄</translation>
    </message>
    <message>
        <source>Mounted Volumes</source>
        <translation type="vanished">已掛載的儲存裝置</translation>
    </message>
    <message>
        <source>File View Options</source>
        <translation type="vanished">檔案檢視選項</translation>
    </message>
    <message>
        <source>Enable Batch Mode</source>
        <translation type="vanished">啟用批次模式</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePage.cpp" line="316"/>
        <source>The folder does not exist or cannot be opened.</source>
        <translation>該資料夾不存在或無法開啟。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePage.cpp" line="465"/>
        <source>No Available Volumes</source>
        <translation>沒有可用的儲存裝置</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePage.cpp" line="69"/>
        <source>%1  ·  %2% used  ·  %3</source>
        <translation>%1  ·  已使用 %2%  ·  %3</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePage.cpp" line="75"/>
        <source>%1  ·  %2</source>
        <translation>%1  ·  %2</translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/widgets/FilePage.cpp" line="220"/>
        <source>%n item(s) selected.</source>
        <translation>
            <numerusform>已選取 %n 個項目。</numerusform>
        </translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::FilePathBar</name>
    <message>
        <location filename="../../../../src/ui/widgets/FilePathBar.cpp" line="134"/>
        <source>Type a folder path, e.g. ~/Documents</source>
        <translation>輸入資料夾路徑，例如 ~/Documents</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePathBar.cpp" line="136"/>
        <source>Type a folder path and press Enter. &quot;~&quot; stands for your home folder, and a relative path is resolved against the current one. Press Escape to go back to the path buttons.</source>
        <translation>輸入資料夾路徑後按 Enter。&quot;~&quot; 代表您的主資料夾，相對路徑會以目前位置為基準解析。按 Escape 可返回路徑按鈕。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePathBar.cpp" line="162"/>
        <source>Click a folder in the path to go there, or click the edit button to type a path (Ctrl+L).</source>
        <translation>按一下路徑中的資料夾即可前往，或按一下編輯按鈕以輸入路徑 (Ctrl+L)。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePathBar.cpp" line="418"/>
        <source>Type a path instead (Ctrl+L)</source>
        <translation>改為輸入路徑 (Ctrl+L)</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePathBar.cpp" line="438"/>
        <source>Show parent folders</source>
        <translation>顯示上層資料夾</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePathBar.cpp" line="90"/>
        <source>Home</source>
        <translation>首頁</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::FileSystemItemNameDialog</name>
    <message>
        <location filename="../../../../src/ui/dialog/FileSystemItemNameDialog.cpp" line="68"/>
        <source>Rename Folder</source>
        <translation>重新命名資料夾</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/FileSystemItemNameDialog.cpp" line="68"/>
        <source>Rename File</source>
        <translation>重新命名檔案</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/FileSystemItemNameDialog.cpp" line="70"/>
        <source>New Folder</source>
        <translation>新增資料夾</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/FileSystemItemNameDialog.cpp" line="70"/>
        <source>New File</source>
        <translation>新增檔案</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/FileSystemItemNameDialog.cpp" line="81"/>
        <source>Rename this folder</source>
        <translation>重新命名此資料夾</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/FileSystemItemNameDialog.cpp" line="81"/>
        <source>Rename this file</source>
        <translation>重新命名此檔案</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/FileSystemItemNameDialog.cpp" line="84"/>
        <source>Create a new folder</source>
        <translation>建立新資料夾</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/FileSystemItemNameDialog.cpp" line="84"/>
        <source>Create a new empty file</source>
        <translation>建立新空白檔案</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/FileSystemItemNameDialog.cpp" line="97"/>
        <source>Location: %1</source>
        <translation>位置：%1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/FileSystemItemNameDialog.cpp" line="101"/>
        <source>Folder name</source>
        <translation>資料夾名稱</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/FileSystemItemNameDialog.cpp" line="102"/>
        <source>File name, e.g. notes.txt</source>
        <translation>檔案名稱，例如 notes.txt</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/FileSystemItemNameDialog.cpp" line="109"/>
        <source>Name:</source>
        <translation>名稱：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/FileSystemItemNameDialog.cpp" line="115"/>
        <source>Create</source>
        <translation>建立</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/FileSystemItemNameDialog.cpp" line="115"/>
        <source>Rename</source>
        <translation>重新命名</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/FileSystemItemNameDialog.cpp" line="184"/>
        <source>Enter a folder name.</source>
        <translation>請輸入資料夾名稱。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/FileSystemItemNameDialog.cpp" line="184"/>
        <source>Enter a file name.</source>
        <translation>請輸入檔案名稱。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/FileSystemItemNameDialog.cpp" line="187"/>
        <source>This name is reserved.</source>
        <translation>此名稱已被保留。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/FileSystemItemNameDialog.cpp" line="190"/>
        <source>The name must not contain path separators.</source>
        <translation>名稱不得包含路徑分隔符號。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/FileSystemItemNameDialog.cpp" line="193"/>
        <source>This name is reserved by the operating system.</source>
        <translation>此名稱已被作業系統保留。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/FileSystemItemNameDialog.cpp" line="196"/>
        <source>Enter a name different from the current one.</source>
        <translation>請輸入不同於目前的名稱。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/FileSystemItemNameDialog.cpp" line="199"/>
        <source>A file or folder with this name already exists.</source>
        <translation>已存在同名的檔案或資料夾。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/FileSystemItemNameDialog.cpp" line="203"/>
        <source>The folder will be renamed in place.</source>
        <translation>資料夾將在原地重新命名。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/FileSystemItemNameDialog.cpp" line="204"/>
        <source>The file will be renamed in place.</source>
        <translation>檔案將在原地重新命名。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/FileSystemItemNameDialog.cpp" line="210"/>
        <source>The folder will be created in the selected location.</source>
        <translation>將在所選位置建立資料夾。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/FileSystemItemNameDialog.cpp" line="211"/>
        <source>An empty file will be created in the selected location.</source>
        <translation>將在所選位置建立一個空檔案。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/FileSystemItemNameDialog.cpp" line="199"/>
        <source>The name must not contain &lt; &gt; : &quot; | ? * or end in a dot or a space.</source>
        <translation>名稱不能包含 &lt; &gt; : &quot; | ? *，也不能以句點或空格結尾。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::FileTreeItemDelegate</name>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeItemDelegate.cpp" line="110"/>
        <source>SIG</source>
        <extracomment>Badge on a detached OpenPGP signature file. Keep it to about three characters.</extracomment>
        <translation>簽章</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeItemDelegate.cpp" line="113"/>
        <source>ENC</source>
        <translation>加密</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeItemDelegate.cpp" line="186"/>
        <source>Detached OpenPGP signature</source>
        <translation>分離式 OpenPGP 簽章</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeItemDelegate.cpp" line="190"/>
        <source>Encrypted or armored OpenPGP file</source>
        <translation>加密或裝甲 OpenPGP 檔案</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::FileTreeView</name>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="591"/>
        <source>Rename</source>
        <translation>重新命名</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="575"/>
        <source>Open</source>
        <translation>開啟</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="605"/>
        <source>Calculate Hash</source>
        <translation>計算雜湊值</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="627"/>
        <source>Compress...</source>
        <translation>壓縮...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="328"/>
        <source>Unable to Open File</source>
        <translation>無法開啟檔案</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="253"/>
        <source>This folder cannot be opened</source>
        <translation>無法開啟此資料夾</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="255"/>
        <source>No file matches &quot;%1&quot;</source>
        <translation>沒有檔案符合「%1」</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="256"/>
        <source>This folder is empty</source>
        <translation>此資料夾是空的</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="329"/>
        <source>The file cannot be read.</source>
        <translation>無法讀取該檔案。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="339"/>
        <source>Unable to Open Folder</source>
        <translation>無法開啟資料夾</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="340"/>
        <source>The folder cannot be opened. Please check permissions.</source>
        <translation>無法開啟該資料夾。請檢查權限。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="388"/>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="597"/>
        <source>Move to Trash</source>
        <translation>移至垃圾桶</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="390"/>
        <source>Move &quot;%1&quot; to Trash?</source>
        <translation>確定要將 &quot;%1&quot; 移至垃圾桶嗎？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="391"/>
        <source>Move %1 selected items to Trash?</source>
        <translation>確定要將選取的 %1 個項目移至垃圾桶嗎？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="413"/>
        <source>Unable to Move to Trash</source>
        <translation>無法移至垃圾桶</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="415"/>
        <source>The item &quot;%1&quot; could not be moved to Trash.</source>
        <translation>無法將項目 &quot;%1&quot; 移至垃圾桶。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="417"/>
        <source>%1 item(s) could not be moved to Trash.</source>
        <translation>無法將 %1 個項目移至垃圾桶。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="422"/>
        <source>Moved %1 item(s) to Trash.</source>
        <translation>已將 %1 個項目移至垃圾桶。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="445"/>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="453"/>
        <source>Unable to Create Folder</source>
        <translation>無法建立資料夾</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="446"/>
        <source>The target folder is not available.</source>
        <translation>目標資料夾不可用。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="454"/>
        <source>The folder could not be created. Please check permissions.</source>
        <translation>無法建立資料夾。請檢查權限。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="462"/>
        <source>Created folder: %1</source>
        <translation>已建立資料夾：%1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="483"/>
        <source>Unable to Create File</source>
        <translation>無法建立檔案</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="484"/>
        <source>The file could not be created. Please check permissions.</source>
        <translation>無法建立檔案。請檢查權限。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="498"/>
        <source>Created file: %1</source>
        <translation>已建立檔案：%1</translation>
    </message>
    <message>
        <source>New name:</source>
        <translation type="vanished">新名稱：</translation>
    </message>
    <message>
        <source>Invalid Name</source>
        <translation type="vanished">無效的名稱</translation>
    </message>
    <message>
        <source>The name must not contain path separators.</source>
        <translation type="vanished">名稱不得包含路徑分隔符號。</translation>
    </message>
    <message>
        <source>Name Already Exists</source>
        <translation type="vanished">名稱已存在</translation>
    </message>
    <message>
        <source>A file or folder with this name already exists.</source>
        <translation type="vanished">已存在同名的檔案或資料夾。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="555"/>
        <source>Unable to Rename</source>
        <translation>無法重新命名</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="556"/>
        <source>The file or folder could not be renamed.</source>
        <translation>無法重新命名該檔案或資料夾。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="562"/>
        <source>Renamed &quot;%1&quot; to &quot;%2&quot;.</source>
        <translation>已將「%1」重新命名為「%2」。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="577"/>
        <source>Open the file in a GpgFrontend editor tab (Enter).</source>
        <translation>在 GpgFrontend 編輯器分頁中開啟檔案 (Enter)。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="584"/>
        <source>Open with Default Application</source>
        <translation>以預設應用程式開啟</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="586"/>
        <source>Hand the item to the application your system uses for it.</source>
        <translation>將項目交由系統預設的應用程式處理。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="592"/>
        <source>Give the item a new name (F2).</source>
        <translation>為項目重新命名 (F2)。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="599"/>
        <source>Move the selected items to the system Trash, where they can still be recovered (Delete).</source>
        <translation>將選取的項目移至系統垃圾桶，仍可復原 (Delete)。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="607"/>
        <source>Compute checksums of the file and show them on the information board, to compare it against a published value.</source>
        <translation>計算檔案的雜湊值並顯示在資訊面板上，以便與公佈的值進行比對。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="613"/>
        <source>Folder</source>
        <translation>資料夾</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="615"/>
        <source>Create a new folder inside the selected folder.</source>
        <translation>在選取的資料夾內建立新資料夾。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="620"/>
        <source>Empty File</source>
        <translation>空白檔案</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="622"/>
        <source>Create an empty file inside the selected folder.</source>
        <translation>在選取的資料夾內建立空白檔案。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="631"/>
        <source>Copy Path</source>
        <translation>複製路徑</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="633"/>
        <source>Copy the full path of the selected items to the clipboard.</source>
        <translation>將選取項目的完整路徑複製到剪貼簿。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="638"/>
        <source>Refresh</source>
        <translation>重新整理</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="639"/>
        <source>Read this folder from disk again.</source>
        <translation>重新從磁碟讀取此資料夾。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="643"/>
        <source>New</source>
        <translation>新增</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="646"/>
        <source>Create a new item in the current folder.</source>
        <translation>在目前資料夾中建立新項目</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="755"/>
        <source>Calculating</source>
        <translation>計算中</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="774"/>
        <source>File Hash Information</source>
        <translation>檔案雜湊資訊</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="828"/>
        <source>Batch mode is enabled. Use Ctrl or Shift to select multiple items.</source>
        <translation>已啟用批次模式。請使用 Ctrl 或 Shift 鍵來選取多個項目。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="987"/>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="995"/>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1025"/>
        <source>Move Failed</source>
        <translation>移動失敗</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="988"/>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1181"/>
        <source>A file or folder named &quot;%1&quot; already exists in the target folder.</source>
        <translation>目標資料夾中已存在名為「%1」的檔案或資料夾。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="996"/>
        <source>Unable to move &quot;%1&quot;.

The target may be on another volume, or you may not have sufficient permissions.</source>
        <translation>無法移動「%1」。

目標可能位於其他儲存裝置，或是您沒有足夠的權限。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1025"/>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1180"/>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1194"/>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1203"/>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1218"/>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1226"/>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1251"/>
        <source>Copy Failed</source>
        <translation>複製失敗</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1026"/>
        <source>The target folder is not writable.</source>
        <translation>目標資料夾無法寫入。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1049"/>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1072"/>
        <source>The source and target folder are the same.</source>
        <translation>來源與目標資料夾相同。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1073"/>
        <source>Cannot put &quot;%1&quot; into itself or one of its subfolders.</source>
        <translation>無法將「%1」放入其自身或其子資料夾中。</translation>
    </message>
    <message>
        <source>Cannot move &quot;%1&quot; into itself or one of its subfolders.</source>
        <translation type="vanished">無法將「%1」移動至其自身或其子資料夾中。</translation>
    </message>
    <message>
        <source>Cannot copy &quot;%1&quot; into itself or one of its subfolders.</source>
        <translation type="vanished">無法將「%1」複製至其自身或其子資料夾中。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1085"/>
        <source>Move Items</source>
        <translation>移動項目</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1088"/>
        <source>Move &quot;%1&quot; to &quot;%2&quot;?</source>
        <translation>確定要將「%1」移動至「%2」嗎？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1090"/>
        <source>Move %1 items to &quot;%2&quot;?</source>
        <translation>確定要將 %1 個項目移動至「%2」嗎？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1094"/>
        <source>Copy Items</source>
        <translation>複製項目</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1097"/>
        <source>Copy &quot;%1&quot; to &quot;%2&quot;?</source>
        <translation>確定要將「%1」複製至「%2」嗎？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1099"/>
        <source>Copy %1 items to &quot;%2&quot;?</source>
        <translation>確定要將 %1 個項目複製至「%2」嗎？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1104"/>
        <source>Move</source>
        <translation>移動</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1104"/>
        <source>Copy</source>
        <translation>複製</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1146"/>
        <source>Moved %1 item(s).</source>
        <translation>已移動 %1 個項目。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1147"/>
        <source>Copied %1 item(s).</source>
        <translation>已複製 %1 個項目。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1153"/>
        <source>Move Partially Completed</source>
        <translation>移動部分完成</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1154"/>
        <source>Copy Partially Completed</source>
        <translation>複製部分完成</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1156"/>
        <source>Some items could not be moved. Please check permissions or whether the target is on another volume.</source>
        <translation>部分項目無法移動。請檢查權限，或確認目標是否位於其他儲存裝置。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1158"/>
        <source>Some items could not be copied. Please check permissions.</source>
        <translation>部分項目無法複製。請檢查權限。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1195"/>
        <source>Unable to copy &quot;%1&quot;. Please check permissions.</source>
        <translation>無法複製「%1」。請檢查權限。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1204"/>
        <source>&quot;%1&quot; is not a regular file or folder.</source>
        <translation>「%1」不是一般檔案或資料夾。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1219"/>
        <source>The target folder &quot;%1&quot; already exists.</source>
        <translation>目標資料夾「%1」已存在。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1227"/>
        <source>Unable to create target folder &quot;%1&quot;.</source>
        <translation>無法建立目標資料夾「%1」。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1252"/>
        <source>Unable to copy &quot;%1&quot;.</source>
        <translation>無法複製「%1」。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1272"/>
        <source>Path copied to clipboard.</source>
        <translation>路徑已複製到剪貼簿。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1273"/>
        <source>%1 paths copied to clipboard.</source>
        <translation>已將 %1 個路徑複製到剪貼簿。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1284"/>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1302"/>
        <source>File list refreshed.</source>
        <translation>檔案列表已重新整理。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1292"/>
        <source>Unable to Refresh</source>
        <translation>無法重新整理</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1293"/>
        <source>The current folder no longer exists or cannot be opened.</source>
        <translation>目前的資料夾已不存在或無法開啟。</translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="416"/>
        <source>Move %n selected item(s) to Trash?</source>
        <translation>
            <numerusform>確定要將選取的 %n 個項目移至垃圾桶嗎？</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="442"/>
        <source>%n item(s) could not be moved to Trash.</source>
        <translation>
            <numerusform>無法將 %n 個項目移至垃圾桶。</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="447"/>
        <source>Moved %n item(s) to Trash.</source>
        <translation>
            <numerusform>已將 %n 個項目移至垃圾桶。</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1161"/>
        <source>Copying</source>
        <translation>複製中</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1188"/>
        <source>... and %1 more.</source>
        <translation>... 還有 %1 個。</translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1202"/>
        <source>Moved %n item(s).</source>
        <translation>
            <numerusform>已移動 %n 個項目。</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1203"/>
        <source>Copied %n item(s).</source>
        <translation>
            <numerusform>已複製 %n 個項目。</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/FileSystemItemRules.cpp" line="153"/>
        <source>&quot;%1&quot; is a link and was not copied.</source>
        <translation>「%1」是連結，因此未複製。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/FileSystemItemRules.cpp" line="159"/>
        <source>&quot;%1&quot; is nested too deeply.</source>
        <translation>「%1」的巢狀層級過深。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/FileSystemItemRules.cpp" line="165"/>
        <source>&quot;%1&quot; already exists in the target folder.</source>
        <translation>目標資料夾中已有「%1」。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/FileSystemItemRules.cpp" line="190"/>
        <source>Unable to create the folder &quot;%1&quot;.</source>
        <translation>無法建立資料夾「%1」。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::FindWidget</name>
    <message>
        <location filename="../../../../src/ui/widgets/FindWidget.cpp" line="47"/>
        <source>Find</source>
        <translation>尋找</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FindWidget.cpp" line="51"/>
        <source>Find:</source>
        <translation>尋找：</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::GRTTreeView</name>
    <message>
        <location filename="../../../../src/ui/widgets/GRTTreeView.cpp" line="103"/>
        <source>No runtime values published yet.</source>
        <translation>尚未發布執行時值。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/GRTTreeView.cpp" line="119"/>
        <source>Copy Key Path</source>
        <translation>複製金鑰路徑</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/GRTTreeView.cpp" line="125"/>
        <source>Copy Value</source>
        <translation>複製值</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/GRTTreeView.cpp" line="131"/>
        <source>Expand All</source>
        <translation>全部展開</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/GRTTreeView.cpp" line="132"/>
        <source>Collapse All</source>
        <translation>全部收合</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::GeneralTab</name>
    <message>
        <source>Clear gpg password cache when closing GpgFrontend.</source>
        <translation type="vanished">關閉 GpgFrontend 時清除 GPG 密碼快取。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGeneral.cpp" line="54"/>
        <source>Base</source>
        <translation>基礎</translation>
    </message>
    <message>
        <source>Module Loading Policy:</source>
        <translation type="vanished">模組載入策略：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGeneral.cpp" line="57"/>
        <source>Only Integrated Modules</source>
        <translation>僅整合模組</translation>
    </message>
    <message>
        <source>All Modules</source>
        <translation type="vanished">所有模組</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGeneral.cpp" line="56"/>
        <source>Module Discovery:</source>
        <translation>模組探索：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGeneral.cpp" line="59"/>
        <source>Also Look For Modules I&apos;ve Added</source>
        <translation>也尋找我已新增的模組</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGeneral.cpp" line="61"/>
        <source>Disable</source>
        <translation>停用</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGeneral.cpp" line="74"/>
        <source>Default Workspace As:</source>
        <translation>預設工作區為：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGeneral.cpp" line="75"/>
        <source>File Panel</source>
        <translation>檔案面板</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGeneral.cpp" line="76"/>
        <source>Text Editor</source>
        <translation>文字編輯器</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGeneral.cpp" line="82"/>
        <source>File Panel Opens At:</source>
        <translation>檔案面板開啟於：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGeneral.cpp" line="93"/>
        <source>Allow only one checked key in the key list.</source>
        <translation>金鑰清單中僅允許勾選一個金鑰。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGeneral.cpp" line="95"/>
        <source>Checking a key unchecks the others, so a recipient from an earlier message is not added to the next one by mistake.</source>
        <translation>勾選一個金鑰會取消勾選其他金鑰，所以不會誤將先前訊息中的收件者加入下一則訊息。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGeneral.cpp" line="98"/>
        <source>Ask before encrypting to more than one recipient.</source>
        <translation>加密給多位收件者前先詢問。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGeneral.cpp" line="100"/>
        <source>Allow undoing encrypt, decrypt and other operations in the text editor.</source>
        <translation>允許在文字編輯器中復原加密、解密及其他操作。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGeneral.cpp" line="103"/>
        <source>Undo keeps the previous text in memory. After encrypting, that is the plaintext.</source>
        <translation>復原會將先前的文字保留在記憶體中。加密之後，該內容即為明文。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGeneral.cpp" line="108"/>
        <source>Warn about keys expiring within:</source>
        <translation>金鑰到期前警告天數：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGeneral.cpp" line="109"/>
        <source> days</source>
        <translation> 天</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGeneral.cpp" line="187"/>
        <source>Profile Workspace</source>
        <translation>設定檔工作區</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGeneral.cpp" line="193"/>
        <source>Home Folder</source>
        <translation>家目錄</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGeneral.cpp" line="196"/>
        <source>Working Directory</source>
        <translation>工作目錄</translation>
    </message>
    <message>
        <source>Use home path as the default path for FilePanel</source>
        <translation type="vanished">使用家目錄作為檔案面板的預設路徑</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGeneral.cpp" line="85"/>
        <source>Cache text editor contents.</source>
        <translation>快取文字編輯器內容。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGeneral.cpp" line="119"/>
        <source>System Default follows your operating system. Choose a language here to override it. GpgFrontend restarts automatically when you change it.</source>
        <translation>系統預設會跟隨您的作業系統。在此選擇一種語言即可覆寫它。變更後 GpgFrontend 會自動重新啟動。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGeneral.cpp" line="72"/>
        <source>Operation</source>
        <translation>操作</translation>
    </message>
    <message>
        <source>Default Engine:</source>
        <translation type="vanished">預設引擎：</translation>
    </message>
    <message>
        <source>rPGP Password Cache TTL (minutes):</source>
        <translation type="vanished">rPGP 密碼快取 TTL（分鐘）：</translation>
    </message>
    <message>
        <source> min</source>
        <translation type="vanished">分鐘</translation>
    </message>
    <message>
        <source>Idle time the rPGP engine keeps an entered passphrase cached. The window is renewed each time the passphrase is used.</source>
        <translation type="vanished">rPGP 引擎保留已輸入通關片語的快取時間。每次使用該通關片語時，計時窗口將重新計算。</translation>
    </message>
    <message>
        <source>rPGP Password Cache Max TTL (minutes):</source>
        <translation type="vanished">rPGP 密碼快取最大 TTL（分鐘）：</translation>
    </message>
    <message>
        <source>Absolute lifetime of a cached passphrase, measured from when it was first entered, regardless of use. Never shorter than the TTL.</source>
        <translation type="vanished">快取通關片語的絕對有效期限，從首次輸入時開始計算，與使用頻率無關。不會短於 TTL。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGeneral.cpp" line="88"/>
        <source>Import files dropped on the Key List without confirmation.</source>
        <translation>匯入拖曳至金鑰列表的檔案時不進行確認。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGeneral.cpp" line="91"/>
        <source>Remember which keys are checked in the key list between restarts.</source>
        <translation>記住在重啟之間金鑰列表中哪些金鑰已被勾選。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGeneral.cpp" line="106"/>
        <source>Use Binary Mode for File Operations</source>
        <translation>檔案操作使用二進位模式</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGeneral.cpp" line="111"/>
        <source>Language</source>
        <translation>語言</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGeneral.cpp" line="118"/>
        <source>NOTE</source>
        <translation>注意</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGeneral.cpp" line="118"/>
        <source>: </source>
        <translation>：</translation>
    </message>
    <message>
        <source>GpgFrontend will restart automatically if you change the language!</source>
        <translation type="vanished">若變更語言，GpgFrontend 將會自動重新啟動！</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGeneral.cpp" line="123"/>
        <source>Data</source>
        <translation>資料</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGeneral.cpp" line="125"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsGeneral.cpp" line="157"/>
        <source>Clear All Data Objects (Total Size: %1)</source>
        <translation>清除所有資料物件（總大小：%1）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGeneral.cpp" line="141"/>
        <source>Reveal in File Explorer</source>
        <translation>在檔案總管中顯示</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGeneral.cpp" line="149"/>
        <source>Confirm</source>
        <translation>確認</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGeneral.cpp" line="150"/>
        <source>Are you sure you want to clear all data objects?
This will result in the loss of all cached form positions, statuses, key servers, etc.</source>
        <translation>您確定要清除所有資料物件嗎？
這將導致所有快取的視窗位置、狀態、金鑰伺服器等資訊遺失。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::GeneralWizard</name>
    <message>
        <location filename="../../../../src/ui/dialog/GeneralWizard.cpp" line="77"/>
        <source>Back</source>
        <translation>上一步</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/GeneralWizard.cpp" line="78"/>
        <source>Continue</source>
        <translation>繼續</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/GeneralWizard.cpp" line="88"/>
        <source>Step %1 of %2</source>
        <translation>第 %1 步，共 %2 步</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::GenerateCardKeyDialog</name>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/GenerateCardKeyDialog.cpp" line="60"/>
        <source>Name</source>
        <translation>姓名</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/GenerateCardKeyDialog.cpp" line="61"/>
        <source>Email</source>
        <translation>電子郵件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/GenerateCardKeyDialog.cpp" line="62"/>
        <source>Comment</source>
        <translation>備註</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/GenerateCardKeyDialog.cpp" line="63"/>
        <source>Expire Date</source>
        <translation>過期日期</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/GenerateCardKeyDialog.cpp" line="64"/>
        <source>Non Expire</source>
        <translation>永不過期</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/GenerateCardKeyDialog.cpp" line="66"/>
        <source>Warning: This Operation will overwrite keys which exist on card!</source>
        <translation>警告：此操作將覆蓋卡片上現有的金鑰！</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/GenerateCardKeyDialog.cpp" line="67"/>
        <source>Generate</source>
        <translation>產生</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/GenerateCardKeyDialog.cpp" line="84"/>
        <source>Card Key Generation</source>
        <translation>卡片金鑰產生</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/GenerateCardKeyDialog.cpp" line="103"/>
        <source>Name must not be empty.</source>
        <translation>姓名不能為空。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/GenerateCardKeyDialog.cpp" line="109"/>
        <source>Name and comment must not contain the characters &apos;(&apos;, &apos;)&apos;, &apos;&lt;&apos;, &apos;&gt;&apos; or control characters.</source>
        <translation>姓名和註解不得包含字元 &apos;(&apos;, &apos;)&apos;, &apos;&lt;&apos;, &apos;&gt;&apos; 或控制字元。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/GenerateCardKeyDialog.cpp" line="115"/>
        <source>Please give a valid email address.</source>
        <translation>請提供有效的電子郵件地址。</translation>
    </message>
    <message>
        <source>Name must contain at least five characters.</source>
        <translation type="vanished">姓名必須至少包含五個字元。</translation>
    </message>
    <message>
        <source>Please give a email address.</source>
        <translation type="vanished">請提供電子郵件地址。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/GenerateCardKeyDialog.cpp" line="158"/>
        <source>Success</source>
        <translation>成功</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/GenerateCardKeyDialog.cpp" line="159"/>
        <source>Card key generation completed successfully.</source>
        <translation>卡片金鑰已成功產生。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/GenerateCardKeyDialog.cpp" line="165"/>
        <source>Generating</source>
        <translation>產生中</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::GenerateRevocationCert</name>
    <message>
        <location filename="../../../../src/ui/function/GenerateRevocationCert.cpp" line="44"/>
        <source>0 -&gt; No Reason.</source>
        <translation>0 -&gt; 無原因。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GenerateRevocationCert.cpp" line="44"/>
        <source>1 -&gt; This key is no more safe.</source>
        <translation>1 -&gt; 此金鑰已不再安全。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GenerateRevocationCert.cpp" line="45"/>
        <source>2 -&gt; Key is outdated.</source>
        <translation>2 -&gt; 金鑰已過期。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GenerateRevocationCert.cpp" line="45"/>
        <source>3 -&gt; Key is no longer used</source>
        <translation>3 -&gt; 金鑰已不再使用</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GenerateRevocationCert.cpp" line="53"/>
        <source>Revocation Certificates</source>
        <translation>吊銷證書</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GenerateRevocationCert.cpp" line="65"/>
        <source>Generate revocation certificate</source>
        <translation>生成吊銷證書</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GenerateRevocationCert.cpp" line="94"/>
        <source>The revocation certificate could not be generated.</source>
        <translation>無法生成吊銷證書。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::GnuPGTab</name>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="51"/>
        <source>General</source>
        <translation>一般</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="52"/>
        <source>Advanced</source>
        <translation>進階</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="54"/>
        <source>Enable GpgME Debug Log</source>
        <translation>啟用 GpgME 除錯日誌</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="56"/>
        <source>Enable verbose GpgME logs for troubleshooting. This may include technical details about GnuPG operations.</source>
        <translation>啟用詳細的 GpgME 日誌以進行故障排除。這可能包含關於 GnuPG 操作的技術細節。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="59"/>
        <source>Use Custom GnuPG</source>
        <translation>使用自訂 GnuPG</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="60"/>
        <source>Select GnuPG Path</source>
        <translation>選擇 GnuPG 路徑</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="62"/>
        <source>Terminate GnuPG background processes on exit</source>
        <translation>退出時終止 GnuPG 背景處理程序</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="64"/>
        <source>This may affect other applications that are using GnuPG.</source>
        <translation>這可能會影響其他正在使用 GnuPG 的應用程式。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="66"/>
        <source>Forbid all GnuPG network connection.</source>
        <translation>禁止所有 GnuPG 網路連線。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="71"/>
        <source>Clear password cache on exit</source>
        <translation>退出時清除密碼快取</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="73"/>
        <source>Ask gpg-agent to forget all cached passphrases when GpgFrontend closes.</source>
        <translation>要求 gpg-agent 在 GpgFrontend 關閉時忘記所有快取的通關片語。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="79"/>
        <source>Select the directory that contains the &quot;gpgconf&quot; executable.</source>
        <translation>選擇包含「gpgconf」執行檔的目錄。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="107"/>
        <source>Open Directory</source>
        <translation>開啟目錄</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="166"/>
        <source>Maintenance</source>
        <translation>維護</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="170"/>
        <source>These operations take effect immediately and are not undone by cancelling this dialog. Restarting components briefly interrupts any in-flight GnuPG operation.</source>
        <translation>這些操作會立即生效，且不會因取消此對話框而復原。重新啟動元件會短暫中斷任何正在進行的 GnuPG 操作。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="177"/>
        <source>Clear Password Cache</source>
        <translation>清除密碼快取</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="178"/>
        <source>Clear Password Cache of GnuPG</source>
        <translation>清除 GnuPG 的密碼快取</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="182"/>
        <source>Clear password cache successfully</source>
        <translation>成功清除密碼快取</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="183"/>
        <source>Failed to clear password cache of GnuPG</source>
        <translation>無法清除 GnuPG 的密碼快取</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="187"/>
        <source>Reload Components</source>
        <translation>重新載入元件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="188"/>
        <source>Reload All GnuPG&apos;s Components</source>
        <translation>重新載入所有 GnuPG 元件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="192"/>
        <source>Reload all the GnuPG&apos;s components successfully</source>
        <translation>成功重新載入所有 GnuPG 元件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="193"/>
        <source>Failed to reload all or one of the GnuPG&apos;s component(s)</source>
        <translation>無法重新載入全部或部分 GnuPG 元件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="197"/>
        <source>Restart Components</source>
        <translation>重新啟動元件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="198"/>
        <source>Restart All GnuPG&apos;s Components</source>
        <translation>重新啟動所有 GnuPG 元件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="202"/>
        <source>Confirm</source>
        <translation>確認</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="203"/>
        <source>Are you sure you want to restart all of GnuPG&apos;s components?
Any GnuPG operation still running will be interrupted.</source>
        <translation>您確定要重新啟動所有 GnuPG 元件嗎？
任何仍在執行的 GnuPG 操作將會中斷。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="210"/>
        <source>Restart all the GnuPG&apos;s components successfully</source>
        <translation>成功重新啟動所有 GnuPG 元件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="211"/>
        <source>Failed to restart all or one of the GnuPG&apos;s component(s)</source>
        <translation>無法重新啟動所有或部分 GnuPG 元件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="235"/>
        <source>GnuPG Unavailable</source>
        <translation>GnuPG 不可用</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="239"/>
        <source>GnuPG cannot start: this key database&apos;s folder path is too long for GnuPG&apos;s agent socket. Choose a key database in a shorter path under Settings, Key Databases.</source>
        <translation>GnuPG 無法啟動：此金鑰資料庫的資料夾路徑對 GnuPG 的代理程式插座而言過長。請在「設定」→「金鑰資料庫」中選擇一個路徑較短的金鑰資料庫。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="284"/>
        <source>Successful Operation</source>
        <translation>操作成功</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="286"/>
        <source>Failed Operation</source>
        <translation>操作失敗</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="383"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="390"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="404"/>
        <source>Illegal GnuPG Path</source>
        <translation>無效的 GnuPG 路徑</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="384"/>
        <source>Target GnuPG Path is not an exists readable directory.</source>
        <translation>目標 GnuPG 路徑不是一個可讀取的目錄。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="391"/>
        <source>Target GnuPG Path is not an absolute path.</source>
        <translation>目標 GnuPG 路徑不是絕對路徑。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="405"/>
        <source>Target GnuPG Path contains no &quot;gpgconf&quot; executable.</source>
        <translation>目標 GnuPG 路徑中不包含「gpgconf」執行檔。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="288"/>
        <source>Nothing To Do</source>
        <translation>無需執行操作</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="289"/>
        <source>No open key database uses GnuPG, so there was nothing to do.</source>
        <translation>沒有已開啟的金鑰資料庫使用 GnuPG，因此無需執行任何操作。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::GpgFrontendApplication</name>
    <message>
        <location filename="../../../../src/ui/GpgFrontendApplication.cpp" line="80"/>
        <source>Standard Exception Thrown</source>
        <translation>發生標準例外狀況</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/GpgFrontendApplication.cpp" line="81"/>
        <source>Oops, an standard exception was thrown during the running of the program. This is not a serious problem, it may be the negligence of the programmer, please report this problem if you can.</source>
        <translation>糟糕，程式執行期間發生了標準例外狀況。這並非嚴重問題，可能是程式設計師的疏忽所致，若可以的話，請回報此問題。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/GpgFrontendApplication.cpp" line="89"/>
        <source>Unhandled Exception Thrown</source>
        <translation>發生未處理的例外狀況</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/GpgFrontendApplication.cpp" line="90"/>
        <source>Oops, an unhandled exception was thrown during the running of the program. This is not a serious problem, it may be the negligence of the programmer, please report this problem if you can.</source>
        <translation>糟糕，程式執行期間發生了未處理的例外狀況。這並非嚴重問題，可能是程式設計師的疏忽所致，若可以的話，請回報此問題。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::GpgOperaHelper</name>
    <message>
        <location filename="../../../../src/ui/function/GpgOperaHelper.cpp" line="220"/>
        <source>Operation Not Supported</source>
        <translation>操作不被支援</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GpgOperaHelper.cpp" line="224"/>
        <source>Operation Cancelled</source>
        <translation>操作已取消</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GpgOperaHelper.cpp" line="228"/>
        <source>Critical Error</source>
        <translation>嚴重錯誤</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GpgOperaHelper.cpp" line="198"/>
        <source>The operation stopped before the engine returned a result.</source>
        <translation>操作在引擎傳回結果前已停止。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GpgOperaHelper.cpp" line="211"/>
        <source>The engine returned no usable result.</source>
        <translation>引擎未傳回可用的結果。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GpgOperaHelper.cpp" line="836"/>
        <source>Another operation is still running. Please wait for it to finish.</source>
        <translation>另一個操作仍在執行中。請等候其完成。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::HtmlViewService</name>
    <message>
        <location filename="../../../../src/ui/html/HtmlViewService.cpp" line="93"/>
        <source>Link Not Opened</source>
        <translation>連結未開啟</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/html/HtmlViewService.cpp" line="94"/>
        <source>This kind of link cannot be opened from a message:

%1</source>
        <translation>此類連結無法從訊息中開啟：

%1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/html/HtmlViewService.cpp" line="100"/>
        <source>Open Link?</source>
        <translation>開啟連結？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/html/HtmlViewService.cpp" line="101"/>
        <source>The message links to this address:

%1

Open it in your browser?</source>
        <translation>此訊息連結至以下位址：

%1

要在瀏覽器中開啟嗎？</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::ImportKeyPackageDialog</name>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ImportKeyPackageDialog.cpp" line="94"/>
        <source>Import keys</source>
        <translation>匯入金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ImportKeyPackageDialog.cpp" line="104"/>
        <source>Import Key Package</source>
        <translation>匯入金鑰套件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ImportKeyPackageDialog.cpp" line="140"/>
        <source>Choose the key package and the key file that came with it. A key file saved beside the package is found by itself.</source>
        <translation>選擇金鑰套件及其隨附的金鑰檔案。若金鑰檔案儲存在套件旁，系統會自動找到它。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ImportKeyPackageDialog.cpp" line="157"/>
        <source>No file chosen yet</source>
        <translation>尚未選擇檔案</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ImportKeyPackageDialog.cpp" line="159"/>
        <source>Browse...</source>
        <translation>瀏覽...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ImportKeyPackageDialog.cpp" line="166"/>
        <source>Key package</source>
        <translation>金鑰套件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ImportKeyPackageDialog.cpp" line="166"/>
        <source>Choose the key package</source>
        <translation>選擇金鑰套件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ImportKeyPackageDialog.cpp" line="168"/>
        <source>Key file</source>
        <translation>金鑰檔案</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ImportKeyPackageDialog.cpp" line="168"/>
        <source>Choose the key file</source>
        <translation>選擇金鑰檔案</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ImportKeyPackageDialog.cpp" line="175"/>
        <source>Use the one beside the package</source>
        <translation>使用套件旁的檔案</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ImportKeyPackageDialog.cpp" line="201"/>
        <source>Enter the PIN that protects the key file. It was chosen when the package was exported. Nothing is imported yet.</source>
        <translation>輸入保護金鑰檔案的 PIN。此 PIN 是在匯出套件時設定的。目前尚未匯入任何內容。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ImportKeyPackageDialog.cpp" line="215"/>
        <source>PIN that protects the key file</source>
        <translation>保護金鑰檔案的 PIN</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ImportKeyPackageDialog.cpp" line="245"/>
        <source>These keys are in the package. Untick any you do not want to import.</source>
        <translation>這些金鑰位於套件中。取消勾選任何您不想匯入的金鑰。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ImportKeyPackageDialog.cpp" line="252"/>
        <source>Select all</source>
        <translation>全選</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ImportKeyPackageDialog.cpp" line="253"/>
        <source>Select none</source>
        <translation>全不選</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ImportKeyPackageDialog.cpp" line="288"/>
        <source>Keys in the package</source>
        <translation>套件中的金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ImportKeyPackageDialog.cpp" line="379"/>
        <source>Choose Key Package</source>
        <translation>選擇金鑰套件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ImportKeyPackageDialog.cpp" line="380"/>
        <source>Key Package</source>
        <translation>金鑰套件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ImportKeyPackageDialog.cpp" line="380"/>
        <location filename="../../../../src/ui/dialog/import_export/ImportKeyPackageDialog.cpp" line="403"/>
        <source>All Files</source>
        <translation>所有檔案</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ImportKeyPackageDialog.cpp" line="402"/>
        <source>Choose Key File</source>
        <translation>選擇金鑰檔案</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ImportKeyPackageDialog.cpp" line="403"/>
        <source>Key File</source>
        <translation>金鑰檔案</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ImportKeyPackageDialog.cpp" line="439"/>
        <source>Chosen by you.</source>
        <translation>由您選擇。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ImportKeyPackageDialog.cpp" line="441"/>
        <source>Found beside the package.</source>
        <translation>在套件旁找到。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ImportKeyPackageDialog.cpp" line="443"/>
        <source>No key file was found beside the package.</source>
        <translation>在套件旁找不到金鑰檔案。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ImportKeyPackageDialog.cpp" line="523"/>
        <source>Opening</source>
        <translation>開啟中</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ImportKeyPackageDialog.cpp" line="610"/>
        <source>Importing</source>
        <translation>匯入中</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ImportKeyPackageDialog.cpp" line="666"/>
        <source>Import Failed</source>
        <translation>匯入失敗</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::InfoBoardReport</name>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="169"/>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="588"/>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="1398"/>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="1401"/>
        <source>Result</source>
        <translation>結果</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="243"/>
        <source>Applied to the current document</source>
        <translation>已套用至目前文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="246"/>
        <source>Not applied to the document</source>
        <translation>未套用至文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="250"/>
        <source>Written</source>
        <translation>已寫入</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="252"/>
        <source>Written to %1</source>
        <translation>已寫入 %1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="256"/>
        <source>Not written: saving failed</source>
        <translation>未寫入：儲存失敗</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="259"/>
        <source>Not written: saving stopped before this file</source>
        <translation>未寫入：儲存作業在此檔案前停止</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="263"/>
        <source>Not saved: the staged output was removed</source>
        <translation>未儲存：暫存輸出已移除</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="267"/>
        <source>Not saved: the staged output could not be removed</source>
        <translation>未儲存：無法移除暫存輸出</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="271"/>
        <source>Withheld: a failed result&apos;s output is not used</source>
        <translation>已扣留：失敗結果的輸出不予使用</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="275"/>
        <source>Not produced</source>
        <translation>未產生</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="287"/>
        <source>apply to document</source>
        <translation>套用至文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="290"/>
        <source>remove staged output</source>
        <translation>移除暫存輸出</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="294"/>
        <source>save file</source>
        <translation>儲存檔案</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="304"/>
        <source>%1 call</source>
        <translation>%1 呼叫</translation>
    </message>
    <message>
        <source> (code %1)</source>
        <translation type="vanished">(代碼 %1)</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="330"/>
        <source>The signer&apos;s public key is not in this key database, so the signature could not be checked.</source>
        <translation>簽署者的公鑰不在此金鑰資料庫中，因此無法檢查簽章。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="335"/>
        <source>The signature does not match the data.</source>
        <translation>簽章與資料不符。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="339"/>
        <source>The signature is valid, but the signer&apos;s key is not fully trusted.</source>
        <translation>簽章有效，但簽署者的金鑰未完全受信任。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="344"/>
        <source>The signature is valid, but the signer&apos;s key has issues.</source>
        <translation>簽章有效，但簽署者的金鑰有問題。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="348"/>
        <source>The signing key has been revoked.</source>
        <translation>簽署金鑰已吊銷。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="351"/>
        <source>The signature has expired.</source>
        <translation>簽章已過期。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="354"/>
        <source>The signing key has expired.</source>
        <translation>簽署金鑰已過期。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="357"/>
        <source>The signing key is not authorized to make signatures.</source>
        <translation>簽署金鑰未獲授權產生簽章。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="361"/>
        <source>The signature could not be verified because of an error.</source>
        <translation>由於發生錯誤，無法驗證簽章。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="368"/>
        <source>The signature has an unrecognized status.</source>
        <translation>簽章狀態無法辨識。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="406"/>
        <source>The operation was cancelled.</source>
        <translation>操作已取消。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="412"/>
        <source>The active engine does not support this operation.</source>
        <translation>作用中的引擎不支援此操作。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="416"/>
        <source>The active engine (%1) does not support this operation.</source>
        <translation>作用中的引擎 (%1) 不支援此操作。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="423"/>
        <source>No result was received for this item before the report was issued.</source>
        <translation>在報告發出前，未收到此項目的結果。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="429"/>
        <source>The engine finished, but the output was not saved because another item in the batch did not succeed.</source>
        <translation>引擎已完成，但因為批次中的另一個項目未成功，所以未儲存輸出。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="438"/>
        <source>The engine finished, but the output could not be applied to the document.</source>
        <translation>引擎已完成，但無法將輸出套用到文件。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="443"/>
        <source>The output was not saved, and its staged copy could not be removed.</source>
        <translation>輸出未儲存，且其暫存副本無法移除。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="448"/>
        <source>The engine finished, but the output could not be saved.</source>
        <translation>引擎已完成，但無法儲存輸出。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="453"/>
        <source>The engine reported an error.</source>
        <translation>引擎回報錯誤。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="457"/>
        <source>The engine returned no usable result.</source>
        <translation>引擎未傳回任何可用的結果。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="462"/>
        <source>The operation failed without a reported reason.</source>
        <translation>操作失敗，但未回報原因。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="469"/>
        <source>The engine reported an error, but the output was kept.</source>
        <translation>引擎回報了錯誤，但輸出已保留。</translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="497"/>
        <source>%n key(s) could not be used.</source>
        <translation>
            <numerusform>%n 個金鑰無法使用。</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="510"/>
        <source>Review the items below.</source>
        <translation>請檢視下列項目。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="524"/>
        <source>Run the operation again when ready.</source>
        <translation>準備好後請再次執行此操作。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="527"/>
        <source>Use a key database with an engine that supports this operation.</source>
        <translation>請使用引擎支援此操作的金鑰資料庫。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="539"/>
        <source>Check that the destination is writable and has free space, then run the operation again.</source>
        <translation>請確認目的地可寫入且有足夠可用空間，然後再次執行操作。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="552"/>
        <source>Import the signer&apos;s public key and verify again.</source>
        <translation>匯入簽署者的公鑰後再驗證一次。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="564"/>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="1765"/>
        <source>Outcome</source>
        <translation>結果</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="592"/>
        <source>Engine result</source>
        <translation>引擎結果</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="598"/>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="1396"/>
        <source>Reason</source>
        <translation>原因</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="615"/>
        <source>Output</source>
        <translation>輸出</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="1212"/>
        <source>Output error</source>
        <translation>輸出錯誤</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="1760"/>
        <source>Operation</source>
        <translation>操作</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="1770"/>
        <source>Items</source>
        <translation>項目</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="1776"/>
        <source>Engine</source>
        <translation>引擎</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="1785"/>
        <source>Reference</source>
        <translation>參考</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="1791"/>
        <source>Issued</source>
        <translation>簽發</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="1798"/>
        <source>Report hash</source>
        <translation>報告雜湊</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="1829"/>
        <source>Engine report</source>
        <translation>引擎報告</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="604"/>
        <source>Message</source>
        <translation>訊息</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="312"/>
        <source>code %1</source>
        <translation>代碼 %1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="620"/>
        <source>Suggestion</source>
        <translation>建議</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="626"/>
        <source>Input SHA-256</source>
        <translation>輸入 SHA-256</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="663"/>
        <source>Details</source>
        <translation>詳細資料</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="697"/>
        <source>Some staged output could not be removed; its location is listed below.</source>
        <translation>部分暫存輸出無法移除；其位置列於下方。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="721"/>
        <source>All output files were written.</source>
        <translation>所有輸出檔案皆已寫入。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="724"/>
        <source>No output files were written.</source>
        <translation>未寫入任何輸出檔案。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="733"/>
        <source>The current document was not changed.</source>
        <translation>目前文件未被變更。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="777"/>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="809"/>
        <source>%1 of %2 items completed.</source>
        <translation>已完成 %2 個項目中的 %1 個。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="847"/>
        <source>Current document</source>
        <translation>目前文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="970"/>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="997"/>
        <source>Succeeded</source>
        <translation>成功</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="973"/>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="1000"/>
        <source>Completed with warnings</source>
        <translation>已完成但有警告</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="976"/>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="1015"/>
        <source>Failed</source>
        <translation>失敗</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="979"/>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="1003"/>
        <source>Cancelled</source>
        <translation>已取消</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="982"/>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="1012"/>
        <source>Not supported</source>
        <translation>不支援</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="985"/>
        <source>Not reported</source>
        <translation>未回報</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="989"/>
        <source>Not saved</source>
        <translation>未儲存</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="1006"/>
        <source>Partially completed</source>
        <translation>部分完成</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="1009"/>
        <source>Incomplete</source>
        <translation>未完成</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="1018"/>
        <source>Partially failed</source>
        <translation>部分失敗</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="1031"/>
        <source>%1 completed (%2 with warnings)</source>
        <translation>%1 已完成（%2 有警告）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="1036"/>
        <source>%1 completed</source>
        <translation>%1 已完成</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="1041"/>
        <source>%1 not saved</source>
        <translation>%1 未儲存</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="1046"/>
        <source>%1 failed</source>
        <translation>%1 失敗</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="1051"/>
        <source>%1 cancelled</source>
        <translation>%1 已取消</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="1056"/>
        <source>%1 not supported</source>
        <translation>%1 不受支援</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="1061"/>
        <source>%1 not reported</source>
        <translation>%1 未回報</translation>
    </message>
    <message>
        <source>Engine error (%1)</source>
        <translation type="vanished">引擎錯誤 (%1)</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="1183"/>
        <source>Engine error</source>
        <translation>引擎錯誤</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="1188"/>
        <source>Application error</source>
        <translation>應用程式錯誤</translation>
    </message>
    <message>
        <source>Engine detail (%1)</source>
        <translation type="vanished">引擎詳細資料 (%1)</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="1195"/>
        <source>Engine detail</source>
        <translation>引擎詳細資料</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="1205"/>
        <source>System: %1</source>
        <translation>系統：%1</translation>
    </message>
    <message>
        <source>Output error (%1)</source>
        <translation type="vanished">輸出錯誤 (%1)</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="1307"/>
        <source>The operation failed. The message below is all that was reported.</source>
        <translation>操作失敗。以下訊息即為所有回報內容。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="1311"/>
        <source>The operation completed with warnings. The message below is all that was reported.</source>
        <translation>操作已完成，但有警告。以下訊息即為所有回報內容。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::InfoBoardWidget</name>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidget.cpp" line="75"/>
        <source>Copy</source>
        <translation>複製</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidget.cpp" line="76"/>
        <source>Save</source>
        <translation>儲存</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidget.cpp" line="77"/>
        <source>Magnify</source>
        <translation>放大</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidget.cpp" line="78"/>
        <source>Clear</source>
        <translation>清除</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidget.cpp" line="80"/>
        <location filename="../../../../src/ui/widgets/InfoBoardWidgetExport.cpp" line="46"/>
        <source>Copy status text</source>
        <translation>複製狀態文字</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidget.cpp" line="81"/>
        <source>Save status text to file</source>
        <translation>將狀態文字儲存至檔案</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidget.cpp" line="82"/>
        <source>Magnify the generated document</source>
        <translation>放大產生的文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidget.cpp" line="83"/>
        <source>Clear status panel</source>
        <translation>清除狀態面板</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidget.cpp" line="130"/>
        <location filename="../../../../src/ui/widgets/InfoBoardWidget.cpp" line="565"/>
        <source>Operation status will appear here.</source>
        <translation>操作狀態將顯示於此。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidget.cpp" line="197"/>
        <source>Status</source>
        <translation>狀態</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidget.cpp" line="198"/>
        <source>Details</source>
        <translation>詳細資訊</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidget.cpp" line="199"/>
        <source>Show the summary report</source>
        <translation>顯示摘要報告</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidget.cpp" line="200"/>
        <source>Show the raw status text</source>
        <translation>顯示原始狀態文字</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="669"/>
        <source>The operation completed successfully.</source>
        <translation>操作已成功完成。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="672"/>
        <source>%1 completed successfully.</source>
        <translation>%1 已成功完成。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="1754"/>
        <location filename="../../../../src/ui/widgets/InfoBoardWidgetDocument.cpp" line="349"/>
        <source>SECURITY OPERATION REPORT</source>
        <translation>安全性操作報告</translation>
    </message>
    <message>
        <source>Completed with warnings — please review the details.</source>
        <translation type="vanished">完成時出現警告 — 請檢視詳細資訊。</translation>
    </message>
    <message>
        <source>%1 completed with warnings — please review the details.</source>
        <translation type="vanished">%1 完成時出現警告 — 請檢視詳細資訊。</translation>
    </message>
    <message>
        <source>The operation failed. See the details for more information.</source>
        <translation type="vanished">操作失敗。請檢視詳細資訊以取得更多說明。</translation>
    </message>
    <message>
        <source>%1 failed. See the details for more information.</source>
        <translation type="vanished">%1 失敗。請檢視詳細資訊以取得更多說明。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidget.cpp" line="306"/>
        <source>Success</source>
        <translation>成功</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidget.cpp" line="308"/>
        <source>Warning</source>
        <translation>警告</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidget.cpp" line="310"/>
        <source>Error</source>
        <translation>錯誤</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="1022"/>
        <location filename="../../../../src/ui/widgets/InfoBoardWidget.cpp" line="313"/>
        <source>Information</source>
        <translation>資訊</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidget.cpp" line="322"/>
        <source>The operation finished and everything checked out.</source>
        <translation>操作完成，所有檢查皆已通過。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidget.cpp" line="324"/>
        <source>The operation finished, but something needs your attention. Read the details below.</source>
        <translation>操作完成，但有些事項需要您注意。請閱讀以下詳細資訊。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidget.cpp" line="328"/>
        <source>The operation failed, or the result cannot be trusted. Read the details below.</source>
        <translation>操作失敗，或結果無法信任。請閱讀以下詳細資訊。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidget.cpp" line="333"/>
        <source>Nothing has been checked yet. The light turns green, orange or red once an operation finishes.</source>
        <translation>尚未進行任何檢查。操作完成後，指示燈會變為綠色、橙色或紅色。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidget.cpp" line="351"/>
        <source>Green</source>
        <translation>綠色</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidget.cpp" line="351"/>
        <source>Everything went well</source>
        <translation>一切順利</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidget.cpp" line="352"/>
        <source>Orange</source>
        <translation>橙色</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidget.cpp" line="353"/>
        <source>Done, but check the details</source>
        <translation>已完成，但請檢查詳細資訊</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidget.cpp" line="354"/>
        <source>Red</source>
        <translation>紅色</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidget.cpp" line="355"/>
        <source>Failed, or the result cannot be trusted</source>
        <translation>失敗，或結果無法信任</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidget.cpp" line="356"/>
        <source>Grey</source>
        <translation>灰色</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidget.cpp" line="357"/>
        <source>Idle, nothing checked yet</source>
        <translation>閒置，尚未檢查任何項目</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidget.cpp" line="390"/>
        <source>[%1] No details available.</source>
        <translation>[%1] 無詳細資訊。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidgetDocument.cpp" line="248"/>
        <source>DETAILS</source>
        <translation>詳細資訊</translation>
    </message>
    <message>
        <source>GPGFRONTEND SECURITY REPORT</source>
        <translation type="vanished">GPGFRONTEND 安全報告</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidgetDocument.cpp" line="194"/>
        <source>No operation yet.
Results will appear here as a summary document.</source>
        <translation>尚未執行任何操作。
結果將以摘要文件的形式顯示於此。</translation>
    </message>
    <message>
        <source>OPERATION</source>
        <translation type="vanished">操作</translation>
    </message>
    <message>
        <source>STATUS</source>
        <translation type="vanished">狀態</translation>
    </message>
    <message>
        <source>ENGINE</source>
        <translation type="vanished">引擎</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidgetExport.cpp" line="44"/>
        <source>Copied</source>
        <translation>已複製</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidgetExport.cpp" line="120"/>
        <location filename="../../../../src/ui/widgets/InfoBoardWidgetExport.cpp" line="153"/>
        <source>Unable to Save</source>
        <translation>無法儲存</translation>
    </message>
    <message>
        <source>The content could not be captured.</source>
        <translation type="vanished">無法擷取內容。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidgetExport.cpp" line="92"/>
        <source>GpgFrontend Security Report</source>
        <translation>GpgFrontend 安全報告</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidgetExport.cpp" line="93"/>
        <source>Cryptographic operation result report</source>
        <translation>密碼學操作結果報告</translation>
    </message>
    <message>
        <source>Hash: </source>
        <translation type="vanished">雜湊：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidgetExport.cpp" line="121"/>
        <source>The image could not be saved.</source>
        <translation>無法儲存影像。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidgetExport.cpp" line="132"/>
        <source>Export Certificate</source>
        <translation>匯出憑證</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidgetExport.cpp" line="133"/>
        <source>PNG Image (*.png);;All Files (*)</source>
        <translation>PNG 影像 (*.png);;所有檔案 (*)</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidgetExport.cpp" line="146"/>
        <source>Save Status Panel Content</source>
        <translation>儲存狀態面板內容</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidgetExport.cpp" line="147"/>
        <source>Text Files (*.txt);;All Files (*)</source>
        <translation>文字檔案 (*.txt);;所有檔案 (*)</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidgetExport.cpp" line="154"/>
        <source>The file could not be saved. Please check the path and permissions.</source>
        <translation>無法儲存檔案。請檢查路徑與權限。</translation>
    </message>
    <message>
        <source>File Hash Information</source>
        <translation type="vanished">檔案雜湊資訊</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidgetResults.cpp" line="208"/>
        <source>Issued:  %1</source>
        <translation>簽發：  %1</translation>
    </message>
    <message>
        <source>Hash: %1</source>
        <translation type="vanished">雜湊： %1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidgetResults.cpp" line="162"/>
        <source>Report status: %1. This seal is GpgFrontend&apos;s report branding; it is not a signature.</source>
        <translation>報告狀態：%1。此印章為 GpgFrontend 的報告品牌標示；並非簽章。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidgetResults.cpp" line="216"/>
        <source>Report hash: %1</source>
        <translation>報告雜湊：%1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidgetResults.cpp" line="225"/>
        <source>Export certificate as PNG image</source>
        <translation>匯出憑證為 PNG 影像</translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/widgets/InfoBoardWidgetResults.cpp" line="277"/>
        <source>… %n more card(s) for this item (%1)</source>
        <translation>
            <numerusform>… 此項目還有 %n 張卡片 (%1)</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidgetResults.cpp" line="279"/>
        <source>Show</source>
        <translation>顯示</translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/widgets/InfoBoardWidgetResults.cpp" line="293"/>
        <source>… %n more item(s): %1</source>
        <translation>
            <numerusform>… 還有 %n 個項目：%1</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidgetResults.cpp" line="295"/>
        <source>Show all</source>
        <translation>顯示全部</translation>
    </message>
    <message>
        <source>Operation: %1</source>
        <translation type="vanished">操作： %1</translation>
    </message>
    <message>
        <source>Status:    %1</source>
        <translation type="vanished">狀態：    %1</translation>
    </message>
    <message>
        <source>SHA-256:   %1</source>
        <translation type="vanished">SHA-256：   %1</translation>
    </message>
    <message>
        <source>Decrypt</source>
        <translation type="vanished">解密</translation>
    </message>
    <message>
        <source>RECIPIENT</source>
        <translation type="vanished">收件者</translation>
    </message>
    <message>
        <source>Sign</source>
        <translation type="vanished">簽署</translation>
    </message>
    <message>
        <source>Verify</source>
        <translation type="vanished">驗證</translation>
    </message>
    <message>
        <source>SIGNER</source>
        <translation type="vanished">簽署者</translation>
    </message>
    <message>
        <source>Engine:    %1</source>
        <translation type="vanished">引擎：    %1</translation>
    </message>
    <message>
        <source>Details:   %1</source>
        <translation type="vanished">詳細資訊：   %1</translation>
    </message>
    <message>
        <source>OK</source>
        <translation type="vanished">確定</translation>
    </message>
    <message>
        <source>Failed</source>
        <translation type="vanished">失敗</translation>
    </message>
    <message>
        <source>… and %1 more</source>
        <translation type="vanished">…以及 %1 項更多</translation>
    </message>
    <message>
        <source>  SHA-256: %1</source>
        <translation type="vanished">SHA-256： %1</translation>
    </message>
    <message>
        <source>  Signer: %1</source>
        <translation type="vanished">簽署者： %1</translation>
    </message>
    <message>
        <source>  Key ID: %1</source>
        <translation type="vanished">金鑰 ID： %1</translation>
    </message>
    <message>
        <source>  Signed: %1</source>
        <translation type="vanished">簽署時間： %1</translation>
    </message>
    <message>
        <source>  Invalid signer: %1 — %2</source>
        <translation type="vanished">無效簽署者： %1 — %2</translation>
    </message>
    <message>
        <source>Encrypt</source>
        <translation type="vanished">加密</translation>
    </message>
    <message>
        <source>  Recipient: %1</source>
        <translation type="vanished">收件者： %1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidgetExport.cpp" line="142"/>
        <source>Replace File</source>
        <translation>取代檔案</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidgetExport.cpp" line="143"/>
        <source>&quot;%1&quot; already exists. Replace it?</source>
        <translation>「%1」已存在。要取代嗎？</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::InfoTab</name>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="280"/>
        <source>Developer</source>
        <translation>開發者</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="258"/>
        <source>A user-friendly OpenPGP tool for encryption, signing, and key management.</source>
        <translation>一款用於加密、簽章與金鑰管理的易用 OpenPGP 工具。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="276"/>
        <source>Developed and maintained by Saturneric.</source>
        <translation>由 Saturneric 開發與維護。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="277"/>
        <source>Report an issue on GitHub</source>
        <translation>在 GitHub 上回報問題</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="277"/>
        <source>About and contact information</source>
        <translation>關於與聯絡資訊</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="286"/>
        <source>Website:</source>
        <translation>網站：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="289"/>
        <source>Documentation:</source>
        <translation>文件：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="290"/>
        <source>User guides and overview</source>
        <translation>使用者指南與概覽</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="292"/>
        <source>Source code:</source>
        <translation>原始碼：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="295"/>
        <source>Release notes:</source>
        <translation>版本公告：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="296"/>
        <source>Changelog and downloads</source>
        <translation>變更記錄與下載</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="300"/>
        <source>Resources</source>
        <translation>資源</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="307"/>
        <source>GpgFrontend is free software, licensed under &lt;a href=&quot;https://www.gnu.org/licenses/gpl-3.0.html&quot;&gt;GPL-3.0-or-later&lt;/a&gt;.</source>
        <translation>GpgFrontend 為自由軟體，採用 &lt;a href=&quot;https://www.gnu.org/licenses/gpl-3.0.html&quot;&gt;GPL-3.0-or-later&lt;/a&gt; 授權。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::InstantMessagingTab</name>
    <message>
        <source>Message Book Phrase</source>
        <translation type="vanished">訊息簿密語</translation>
    </message>
    <message>
        <source>A long secret you share with one friend. It makes your messages look like random text, so nobody can tell they are PGP at all. You and your friend must use exactly the same phrase.</source>
        <translation type="vanished">一個您與朋友共享的長秘密。它讓您的訊息看起來像隨機文字，因此沒人能夠看出它們是 PGP。您和朋友必須使用完全相同的短語。</translation>
    </message>
    <message>
        <source>No phrase set. Messages use the built-in default book.</source>
        <translation type="vanished">未設定密語。訊息將使用內建的預設簿。</translation>
    </message>
    <message>
        <source>Generate</source>
        <translation type="vanished">產生</translation>
    </message>
    <message>
        <source>Create a new random phrase. Share it with your friend so you both use the same one.</source>
        <translation type="vanished">建立一個新的隨機密語。與朋友分享，以便你們使用相同的密語。</translation>
    </message>
    <message>
        <source>Show</source>
        <translation type="vanished">顯示</translation>
    </message>
    <message>
        <source>Show or hide the phrase.</source>
        <translation type="vanished">顯示或隱藏密語。</translation>
    </message>
    <message>
        <source>Copy</source>
        <translation type="vanished">複製</translation>
    </message>
    <message>
        <source>Copy the phrase to the clipboard.</source>
        <translation type="vanished">將密語複製到剪貼簿。</translation>
    </message>
    <message>
        <source>Paste</source>
        <translation type="vanished">貼上</translation>
    </message>
    <message>
        <source>Replace the phrase with the one on the clipboard.</source>
        <translation type="vanished">以剪貼簿上的內容取代密語。</translation>
    </message>
    <message>
        <source>Clear</source>
        <translation type="vanished">清除</translation>
    </message>
    <message>
        <source>Remove the phrase and fall back to the default book.</source>
        <translation type="vanished">移除片語並回復為預設書本。</translation>
    </message>
    <message>
        <source>Book Fingerprint</source>
        <translation type="vanished">書本指紋</translation>
    </message>
    <message>
        <source>A short code made from your phrase. Read it out with your friend to be sure you both have the same one. Unlike the phrase, this code is safe to say out loud.</source>
        <translation type="vanished">由您的片語產生的簡短代碼。與朋友大聲朗讀，以確認雙方使用相同代碼。與片語不同，此代碼可以公開說出。</translation>
    </message>
    <message>
        <source>Copy the fingerprint to the clipboard.</source>
        <translation type="vanished">複製指紋到剪貼簿。</translation>
    </message>
    <message>
        <source>The phrase is stored in the encrypted cache, never in the settings file. Send it to your friend over a private channel.</source>
        <translation type="vanished">片語儲存在加密的快取中，絕不會儲存在設定檔中。請透過私人管道傳送給您的朋友。</translation>
    </message>
    <message>
        <source>Hide</source>
        <translation type="vanished">隱藏</translation>
    </message>
    <message>
        <source>No phrase set. Using the built-in default.</source>
        <translation type="vanished">未設定片語。使用內建預設值。</translation>
    </message>
    <message>
        <source>Phrase set. %1 characters.</source>
        <translation type="vanished">已設定片語。%1 個字元。</translation>
    </message>
    <message>
        <source>Calculating…</source>
        <translation type="vanished">計算中…</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::IntroPage</name>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="314"/>
        <source>Welcome to GpgFrontend</source>
        <translation>歡迎使用 GpgFrontend</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="315"/>
        <source>Let&apos;s get you started in just a moment.</source>
        <translation>讓我們馬上為您開始。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="318"/>
        <source>A simple, privacy-focused OpenPGP tool for text, files, and keys.</source>
        <translation>一款簡潔且注重隱私的 OpenPGP 工具，用於文字、檔案與金鑰。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="321"/>
        <source>Language:</source>
        <translation>語言：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="322"/>
        <source>System Default</source>
        <translation>系統預設</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="325"/>
        <source>&lt;b&gt;GpgFrontend&lt;/b&gt; helps you encrypt, decrypt, sign, and verify messages and files with OpenPGP. This short wizard will point you to the most useful places to start.</source>
        <translation>&lt;b&gt;GpgFrontend&lt;/b&gt; 協助您使用 OpenPGP 加密、解密、簽章及驗證訊息與檔案。此簡短精靈將引導您前往最實用的入門位置。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="344"/>
        <source>You can change update checking, key database, and appearance settings later from the application settings.</source>
        <translation>您稍後可在應用程式設定中變更更新檢查、金鑰資料庫及外觀設定。</translation>
    </message>
    <message>
        <source>You can change language, update checking, key database, and appearance settings later from the application settings.</source>
        <translation type="vanished">您稍後可在應用程式設定中變更語言、更新檢查、金鑰資料庫及外觀設定。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="330"/>
        <source>Star GpgFrontend on GitHub</source>
        <translation>在 GitHub 上為 GpgFrontend 加星</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="331"/>
        <source>GpgFrontend is free and open source. A star helps more people discover it and keeps the project moving forward.</source>
        <translation>GpgFrontend 是免費且開源的。您的加星能幫助更多人發現它，並推動專案持續發展。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="335"/>
        <source>Open the overview page</source>
        <translation>開啟概覽頁面</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="336"/>
        <source>Get a quick tour of the main features and common workflows.</source>
        <translation>快速瀏覽主要功能與常見工作流程。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="339"/>
        <source>Fundamental concepts</source>
        <translation>基本概念</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="340"/>
        <source>Understand public keys, private keys, encryption, signing, and trust.</source>
        <translation>了解公開金鑰、私密金鑰、加密、簽章與信任。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="317"/>
        <source>Pick your language. Then see where to start.</source>
        <translation>選擇您的語言，然後看看從哪裡開始。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="327"/>
        <source>&lt;b&gt;GpgFrontend&lt;/b&gt; encrypts, decrypts, signs and checks text and files with OpenPGP. This window shows you where to start.</source>
        <translation>&lt;b&gt;GpgFrontend&lt;/b&gt; 使用 OpenPGP 加密、解密、簽署及驗證文字與檔案。此視窗將告訴您從哪裡開始。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="336"/>
        <source>Fundamental Concepts</source>
        <translation>基本概念</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="337"/>
        <source>New to OpenPGP? Read this first. It explains what a key is and how encryption works, in plain words.</source>
        <translation>初次接觸 OpenPGP？請先閱讀此處。它以淺顯的文字說明什麼是金鑰，以及加密如何運作。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="340"/>
        <source>The Main Window</source>
        <translation>主視窗</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="341"/>
        <source>Learn where things are in the main window.</source>
        <translation>了解主視窗中各項功能的位置。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="344"/>
        <source>Nothing in this window is permanent. You can change everything it sets later in Settings.</source>
        <translation>此視窗中的設定並非永久。您之後可以在設定中變更它設定的所有內容。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::KeyActionState</name>
    <message>
        <location filename="../../../../src/ui/main_window/KeyActionState.cpp" line="44"/>
        <source>Select a key first.</source>
        <translation>請先選取一個金鑰。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyActionState.cpp" line="49"/>
        <source>Select exactly one key for this.</source>
        <translation>請為此操作僅選取一個金鑰。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyActionState.cpp" line="54"/>
        <source>Only available for a key, not a key group.</source>
        <translation>僅適用於單一金鑰，不適用於金鑰群組。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyActionState.cpp" line="60"/>
        <source>Only available for a key you own the private half of.</source>
        <translation>僅適用於您擁有私鑰的金鑰。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyActionState.cpp" line="66"/>
        <source>Check or select at least one key first.</source>
        <translation>請先勾選或選取至少一個金鑰。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyActionState.cpp" line="138"/>
        <source>This key carries no email address.</source>
        <translation>此金鑰未包含電子郵件地址。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyActionState.cpp" line="176"/>
        <source>You need a private key to certify with.</source>
        <translation>您需要私鑰才能進行認證。</translation>
    </message>
    <message>
        <source>Certifying is for vouching for someone else&apos;s key.</source>
        <translation type="vanished">認證用於為他人的金鑰擔保。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyActionState.cpp" line="198"/>
        <source>Tick the box beside at least one key first.</source>
        <translation>請先勾選至少一個金鑰旁的核取方塊。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyActionState.cpp" line="220"/>
        <source>Expiry can only be changed on keys you own.</source>
        <translation>僅能變更您自己金鑰的有效期限。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyActionState.cpp" line="231"/>
        <source>This keyring holds no private keys.</source>
        <translation>此金鑰環中不包含任何私鑰。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::KeyAlgoEditor</name>
    <message>
        <location filename="../../../../src/ui/widgets/KeyAlgoEditor.cpp" line="86"/>
        <source>Encrypt</source>
        <translation>加密</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyAlgoEditor.cpp" line="87"/>
        <source>Sign</source>
        <translation>簽署</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyAlgoEditor.cpp" line="88"/>
        <source>Authenticate</source>
        <translation>驗證</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyAlgoEditor.cpp" line="101"/>
        <source>Algorithm</source>
        <translation>演算法</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyAlgoEditor.cpp" line="102"/>
        <source>Key length</source>
        <translation>金鑰長度</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyAlgoEditor.cpp" line="103"/>
        <source>Paired with</source>
        <translation>搭配</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyAlgoEditor.cpp" line="104"/>
        <source>Its key length</source>
        <translation>其金鑰長度</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyAlgoEditor.cpp" line="105"/>
        <source>Usage</source>
        <translation>用途</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyAlgoEditor.cpp" line="106"/>
        <source>Expires</source>
        <translation>到期</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyAlgoEditor.cpp" line="109"/>
        <source>A hybrid algorithm combines a post-quantum algorithm with a classical one, so the key stays safe if either is broken.</source>
        <translation>混合演算法會將後量子演算法與傳統演算法結合，因此即使其中一種演算法被破解，金鑰仍能保持安全。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::KeyCategoryEditDialog</name>
    <message>
        <location filename="../../../../src/ui/dialog/KeyCategoryEditDialog.cpp" line="186"/>
        <source>Edit Category</source>
        <translation>編輯分類</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyCategoryEditDialog.cpp" line="186"/>
        <source>New Category</source>
        <translation>新增分類</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyCategoryEditDialog.cpp" line="191"/>
        <source>Edit Key Category</source>
        <translation>編輯金鑰分類</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyCategoryEditDialog.cpp" line="191"/>
        <source>Create a Key Category</source>
        <translation>建立金鑰分類</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyCategoryEditDialog.cpp" line="198"/>
        <source>Categories sort keys into your own groups in the key list. A key can belong to several categories.</source>
        <translation>分類可將金鑰清單中的金鑰整理成您自己的群組。一個金鑰可以屬於多個分類。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyCategoryEditDialog.cpp" line="222"/>
        <source>e.g. Work Contacts</source>
        <translation>例如：工作聯絡人</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyCategoryEditDialog.cpp" line="268"/>
        <source>Custom Colour</source>
        <translation>自訂顏色</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyCategoryEditDialog.cpp" line="270"/>
        <source>Custom Colour...</source>
        <translation>自訂顏色...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyCategoryEditDialog.cpp" line="285"/>
        <source>Name</source>
        <translation>名稱</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyCategoryEditDialog.cpp" line="286"/>
        <source>Colour</source>
        <translation>顏色</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyCategoryEditDialog.cpp" line="294"/>
        <source>Save</source>
        <translation>儲存</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyCategoryEditDialog.cpp" line="294"/>
        <source>Create</source>
        <translation>建立</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyCategoryEditDialog.cpp" line="295"/>
        <source>Cancel</source>
        <translation>取消</translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/dialog/KeyCategoryEditDialog.cpp" line="308"/>
        <source>%n selected key(s) will be added to this category.</source>
        <translation>
            <numerusform>%n 個選取的金鑰將加入此分類。</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyCategoryEditDialog.cpp" line="362"/>
        <source>Custom Colour (%1)...</source>
        <translation>自訂色彩 (%1)...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyCategoryEditDialog.cpp" line="373"/>
        <source>Choose Category Colour</source>
        <translation>選擇分類顏色</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyCategoryEditDialog.cpp" line="394"/>
        <source>Category Name</source>
        <translation>分類名稱</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::KeyCategoryRules</name>
    <message>
        <location filename="../../../../src/ui/dialog/KeyCategoryRules.cpp" line="82"/>
        <source>The name is too long.</source>
        <translation>名稱過長。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyCategoryRules.cpp" line="86"/>
        <source>A category with this name already exists.</source>
        <translation>已有使用此名稱的分類。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyCategoryRules.cpp" line="101"/>
        <source>Red</source>
        <translation>紅色</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyCategoryRules.cpp" line="102"/>
        <source>Orange</source>
        <translation>橘色</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyCategoryRules.cpp" line="104"/>
        <source>Amber</source>
        <translation>琥珀色</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyCategoryRules.cpp" line="106"/>
        <source>Yellow</source>
        <translation>黃色</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyCategoryRules.cpp" line="108"/>
        <source>Lime</source>
        <translation>萊姆色</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyCategoryRules.cpp" line="110"/>
        <source>Green</source>
        <translation>綠色</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyCategoryRules.cpp" line="112"/>
        <source>Emerald</source>
        <translation>翡翠綠</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyCategoryRules.cpp" line="114"/>
        <source>Teal</source>
        <translation>藍綠色</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyCategoryRules.cpp" line="116"/>
        <source>Cyan</source>
        <translation>青色</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyCategoryRules.cpp" line="119"/>
        <source>Sky</source>
        <translation>天藍色</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyCategoryRules.cpp" line="120"/>
        <source>Blue</source>
        <translation>藍色</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyCategoryRules.cpp" line="122"/>
        <source>Indigo</source>
        <translation>靛藍色</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyCategoryRules.cpp" line="124"/>
        <source>Violet</source>
        <translation>紫羅蘭色</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyCategoryRules.cpp" line="126"/>
        <source>Purple</source>
        <translation>紫色</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyCategoryRules.cpp" line="128"/>
        <source>Fuchsia</source>
        <translation>紫紅色</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyCategoryRules.cpp" line="130"/>
        <source>Pink</source>
        <translation>粉紅色</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyCategoryRules.cpp" line="132"/>
        <source>Rose</source>
        <translation>玫瑰色</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyCategoryRules.cpp" line="134"/>
        <source>Brown</source>
        <translation>棕色</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyCategoryRules.cpp" line="136"/>
        <source>Navy</source>
        <translation>海軍藍</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyCategoryRules.cpp" line="138"/>
        <source>Stone</source>
        <translation>石色</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::KeyDatabaseEditDialog</name>
    <message>
        <source>Key Database Name</source>
        <translation type="vanished">金鑰資料庫名稱</translation>
    </message>
    <message>
        <source>Key Database Path</source>
        <translation type="vanished">金鑰資料庫路徑</translation>
    </message>
    <message>
        <source>Key Database Engine</source>
        <translation type="vanished">金鑰資料庫引擎</translation>
    </message>
    <message>
        <source>Select A Key Database Path</source>
        <translation type="vanished">選擇金鑰資料庫路徑</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyDatabaseEditDialog.cpp" line="140"/>
        <source>Convert to Relative Path</source>
        <translation>轉換為相對路徑</translation>
    </message>
    <message>
        <source>Key Database Info</source>
        <translation type="vanished">金鑰資料庫資訊</translation>
    </message>
    <message>
        <source>Key Database Path (Automatically Generated)</source>
        <translation type="vanished">金鑰資料庫路徑（自動產生）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyDatabaseEditDialog.cpp" line="136"/>
        <source>Name</source>
        <translation>名稱</translation>
    </message>
    <message>
        <source>Path</source>
        <translation type="vanished">路徑</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyDatabaseEditDialog.cpp" line="138"/>
        <source>Engine</source>
        <translation>引擎</translation>
    </message>
    <message>
        <source>Mode</source>
        <translation type="vanished">模式</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyDatabaseEditDialog.cpp" line="139"/>
        <source>Choose Folder…</source>
        <translation>選擇資料夾…</translation>
    </message>
    <message>
        <source>Automatic</source>
        <translation type="vanished">自動</translation>
    </message>
    <message>
        <source>Manual</source>
        <translation type="vanished">手動</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyDatabaseEditDialog.cpp" line="137"/>
        <source>Folder</source>
        <translation>資料夾</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyDatabaseEditDialog.cpp" line="141"/>
        <source>e.g. Personal Keys</source>
        <translation>例如：個人金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyDatabaseEditDialog.cpp" line="159"/>
        <source>Open Directory</source>
        <translation>開啟目錄</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyDatabaseEditDialog.cpp" line="171"/>
        <source>Illegal GnuPG Key Database Path</source>
        <translation>無效的 GnuPG 金鑰資料庫路徑</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyDatabaseEditDialog.cpp" line="172"/>
        <source>Target GnuPG Key Database Path is not an exists readable directory.</source>
        <translation>目標 GnuPG 金鑰資料庫路徑不是一個存在且可讀的目錄。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyDatabaseEditDialog.cpp" line="228"/>
        <source>Add Key Database</source>
        <translation>新增金鑰資料庫</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyDatabaseEditDialog.cpp" line="229"/>
        <source>New key database in your profile</source>
        <translation>在您的設定檔中建立新的金鑰資料庫</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyDatabaseEditDialog.cpp" line="231"/>
        <source>GpgFrontend picks the folder and keeps it inside your profile, so this key database travels with it. Just choose a name.</source>
        <translation>GpgFrontend 會選擇資料夾並將其保留在您的設定檔內，因此此金鑰資料庫會隨之攜帶。只需選擇一個名稱。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyDatabaseEditDialog.cpp" line="236"/>
        <source>Rename Key Database</source>
        <translation>重新命名金鑰資料庫</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyDatabaseEditDialog.cpp" line="237"/>
        <source>Rename this key database</source>
        <translation>重新命名此金鑰資料庫</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyDatabaseEditDialog.cpp" line="238"/>
        <source>The folder it is kept in is named after it, and is renamed too.</source>
        <translation>存放該金鑰資料庫的資料夾名稱取自該金鑰資料庫，重新命名時也會一併變更。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyDatabaseEditDialog.cpp" line="243"/>
        <source>Add Key Database On This Computer</source>
        <translation>在此電腦上新增金鑰資料庫</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyDatabaseEditDialog.cpp" line="244"/>
        <source>New key database on this computer</source>
        <translation>在此電腦上建立新的金鑰資料庫</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyDatabaseEditDialog.cpp" line="246"/>
        <source>Choose a folder yourself. A key database outside your profile belongs to this computer alone, and a profile package never carries it.</source>
        <translation>自行選擇資料夾。位於設定檔之外的金鑰資料庫僅屬於這台電腦，設定檔封裝永遠不會攜帶它。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyDatabaseEditDialog.cpp" line="252"/>
        <source>Edit Key Database</source>
        <translation>編輯金鑰資料庫</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyDatabaseEditDialog.cpp" line="253"/>
        <source>Key database on this computer</source>
        <translation>此電腦上的金鑰資料庫</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyDatabaseEditDialog.cpp" line="255"/>
        <source>This key database belongs to this computer alone, and a profile package never carries it.</source>
        <translation>此金鑰資料庫僅屬於這台電腦，設定檔套件絕不會攜帶它。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyDatabaseEditDialog.cpp" line="305"/>
        <source>Choose a name first</source>
        <translation>請先選擇名稱</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyDatabaseEditDialog.cpp" line="306"/>
        <source>No folder chosen yet</source>
        <translation>尚未選擇資料夾</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyDatabaseEditDialog.cpp" line="362"/>
        <source>&quot;%1&quot; is reserved for the Built-in Key Database. Turn that one on in its section of the Key Databases settings, or pick another name.</source>
        <translation>「%1」為內建金鑰資料庫保留。請在金鑰資料庫設定的對應區段中啟用該資料庫，或選擇其他名稱。</translation>
    </message>
    <message>
        <source>GpgFrontend picks a safe location for you. Just choose a name.</source>
        <translation type="vanished">GpgFrontend 會為您選取安全位置，只需選擇名稱即可。</translation>
    </message>
    <message>
        <source>Pick an existing folder yourself. For advanced setups.</source>
        <translation type="vanished">自行選取現有資料夾，適用於進階設定。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyDatabaseEditDialog.cpp" line="353"/>
        <source>The key database name cannot be empty.</source>
        <translation>金鑰資料庫名稱不能為空。</translation>
    </message>
    <message>
        <source>&quot;%1&quot; is the name of the key database GpgFrontend derives from your OpenPGP engine. Turn that one on with the checkbox in Key Database settings, or pick another name.</source>
        <translation type="vanished">「%1」是 GpgFrontend 從您的 OpenPGP 引擎衍生的金鑰資料庫名稱。請在金鑰資料庫設定中勾選該選項，或選擇其他名稱。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyDatabaseEditDialog.cpp" line="370"/>
        <source>The key database path cannot be empty.</source>
        <translation>金鑰資料庫路徑不能為空。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyDatabaseEditDialog.cpp" line="381"/>
        <source>A key database with the name &apos;%1&apos; already exists. Please choose a different name.</source>
        <translation>名稱為 &apos;%1&apos; 的金鑰資料庫已存在。請選擇其他名稱。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::KeyDatabasesTab</name>
    <message>
        <source>Name</source>
        <translation type="vanished">名稱</translation>
    </message>
    <message>
        <source>Backend Type</source>
        <translation type="vanished">後端類型</translation>
    </message>
    <message>
        <source>Status</source>
        <translation type="vanished">狀態</translation>
    </message>
    <message>
        <source>Path</source>
        <translation type="vanished">路徑</translation>
    </message>
    <message>
        <source>Real Path</source>
        <translation type="vanished">實際路徑</translation>
    </message>
    <message>
        <source>Add New Key Database</source>
        <translation type="vanished">新增金鑰資料庫</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="510"/>
        <source>Unreadable Key Database Settings</source>
        <translation>無法讀取的金鑰資料庫設定</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="511"/>
        <source>Your saved key database list exists but could not be read. This usually means it was written by another installation, or with a different application key.</source>
        <translation>您的已儲存金鑰資料庫清單存在但無法讀取。這通常表示它是由其他安裝程式或使用不同的應用程式金鑰寫入的。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="515"/>
        <source>Saving now replaces it with the list shown here. The previous list cannot be recovered afterwards.</source>
        <translation>立即儲存會將其取代為此處顯示的清單。先前的清單之後無法復原。</translation>
    </message>
    <message>
        <source>N/A</source>
        <translation type="vanished">不適用</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1075"/>
        <source>No Key Database Selected</source>
        <translation>未選擇金鑰資料庫</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1076"/>
        <source>Please select a key database to edit.</source>
        <translation>請選擇一個要編輯的金鑰資料庫。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1029"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1160"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1258"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1324"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1654"/>
        <source>Duplicate Key Database Paths</source>
        <translation>重複的金鑰資料庫路徑</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="831"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1385"/>
        <source>Remove Reference</source>
        <translation>移除參照</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="833"/>
        <source>Forget this key database. Its folder is left as it is.</source>
        <translation>移除此金鑰資料庫的參照。其資料夾會保持原樣。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="835"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1378"/>
        <source>Move to Recycle Bin</source>
        <translation>移至資源回收筒</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="837"/>
        <source>Remove this key database from the list. Its folder and keys stay in the Recycle Bin.</source>
        <translation>從清單移除此金鑰資料庫。其資料夾與金鑰會留在資源回收筒。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1161"/>
        <source>The edited key database path duplicates a previously existing one.</source>
        <translation>編輯後的金鑰資料庫路徑與現有的路徑重複。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1152"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1247"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1316"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1647"/>
        <source>Invalid Key Database Paths</source>
        <translation>無效的金鑰資料庫路徑</translation>
    </message>
    <message>
        <source>Use this computer&apos;s default key database</source>
        <translation type="vanished">使用此電腦的預設金鑰資料庫</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="345"/>
        <source>Add Key Database</source>
        <translation>新增金鑰資料庫</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="347"/>
        <source>Add Key Database On This Computer</source>
        <translation>在此電腦上新增金鑰資料庫</translation>
    </message>
    <message>
        <source>The OpenPGP engine on this computer does not report a key database, so there is no default one to use.</source>
        <translation type="vanished">此電腦上的 OpenPGP 引擎未回報金鑰資料庫，因此沒有預設的金鑰資料庫可用。</translation>
    </message>
    <message>
        <source>Always available on this computer, and always channel 0.</source>
        <translation type="vanished">在此電腦上永遠可用，且永遠為通道 0。</translation>
    </message>
    <message>
        <source>Always channel 0. Never included in a profile package: whoever opens your profile elsewhere gets their own.</source>
        <translation type="vanished">永遠為通道 0。絕不包含在設定檔套件中：在其他地方開啟您的設定檔的人會獲得自己的金鑰資料庫。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="937"/>
        <source>This folder could not be resolved on this computer.</source>
        <translation>此資料夾在此電腦上無法解析。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="966"/>
        <source>No key databases of your own yet. One you add here is kept inside your profile and travels with it.</source>
        <translation>您還沒有自己的金鑰資料庫。您在此新增的金鑰資料庫會保存在您的設定檔中並隨之移動。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="968"/>
        <source>Kept inside your profile, and carried by a profile package.</source>
        <translation>保存在您的設定檔中，並由設定檔套件攜帶。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="976"/>
        <source>Nothing here yet. A key database you add on this tab stays on this computer: a profile package never carries it, and it is always opened after the ones inside your profile.</source>
        <translation>這裡還沒有任何內容。您在此標籤頁新增的金鑰資料庫會保留在此電腦上：設定檔套件絕不會攜帶它，而且它總是在您設定檔內的金鑰資料庫之後開啟。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="979"/>
        <source>Key databases outside your profile. They belong to this computer alone: a profile package never carries them, and they are always opened after the ones inside your profile.</source>
        <translation>您設定檔之外的金鑰資料庫。它們僅屬於此電腦：設定檔套件絕不會攜帶它們，而且它們總是在您設定檔內的金鑰資料庫之後開啟。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1007"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1203"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1296"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1610"/>
        <source>Currently, GpgFrontend supports a maximum of %1 key databases. Please remove an existing database to add a new one.</source>
        <translation>目前，GpgFrontend 最多支援 %1 個金鑰資料庫。請移除現有的資料庫以新增新的資料庫。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1030"/>
        <source>A key database on this page already uses this computer&apos;s default key database folder. Remove it first, then turn this on.</source>
        <translation>此頁面上的某個金鑰資料庫已使用此電腦的預設金鑰資料庫資料夾。請先將其移除，然後再開啟此選項。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1053"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1365"/>
        <source>Key Database Required</source>
        <translation>需要金鑰資料庫</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1054"/>
        <source>GpgFrontend needs at least one key database. Add another one first, then turn this off.</source>
        <translation>GpgFrontend 至少需要一個金鑰資料庫。請先新增另一個，然後再關閉此選項。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1121"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1130"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1224"/>
        <source>Key Database Folder Already Exists</source>
        <translation>金鑰資料庫資料夾已存在</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1122"/>
        <source>A folder named &quot;%1&quot; is in the Recycle Bin. Restore it or delete it permanently, or choose another name.</source>
        <translation>資源回收筒中已有名為「%1」的資料夾。請將其還原或永久刪除，或改用其他名稱。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1131"/>
        <source>A folder named after &apos;%1&apos; is already there. Its contents are not ours to replace, so choose another name.</source>
        <translation>已經有名為 &apos;%1&apos; 的資料夾。其內容不是我們能取代的，請選擇其他名稱。</translation>
    </message>
    <message>
        <source>Failed to Rename Key Database Folder</source>
        <translation type="vanished">無法重新命名金鑰資料庫資料夾</translation>
    </message>
    <message>
        <source>GpgFrontend could not rename the folder this key database is kept in. It may still be in use; try again after restarting GpgFrontend.</source>
        <translation type="vanished">GpgFrontend 無法重新命名此金鑰資料庫所在的資料夾。該資料夾可能仍在使用中；請在重新啟動 GpgFrontend 後再試一次。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1153"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1248"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1317"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1648"/>
        <source>The edited key database path is not a valid path that GpgFrontend can use</source>
        <translation>編輯後的金鑰資料庫路徑不是 GpgFrontend 可使用的有效路徑</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1006"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1202"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1295"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1609"/>
        <source>Maximum Key Database Limit Reached</source>
        <translation>已達金鑰資料庫數量上限</translation>
    </message>
    <message>
        <source>Currently, GpgFrontend supports a maximum of 8 key databases. Please remove an existing database to add a new one.</source>
        <translation type="vanished">目前 GpgFrontend 最多支援 8 個金鑰資料庫。請先移除現有的資料庫以新增一個。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1259"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1325"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1655"/>
        <source>The newly added key database path duplicates a previously existing one.</source>
        <translation>新加入的金鑰資料庫路徑與現有的路徑重複。</translation>
    </message>
    <message>
        <source>Invalid Key Database Path</source>
        <translation type="vanished">無效的金鑰資料庫路徑</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="224"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="780"/>
        <source>Used when an operation does not explicitly select a key database.</source>
        <translation>當操作未明確選擇金鑰資料庫時使用。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="226"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="308"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="350"/>
        <source>Use as Default</source>
        <translation>設為預設</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="228"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="256"/>
        <source>Copy Folder Path</source>
        <translation>複製資料夾路徑</translation>
    </message>
    <message>
        <source>Move Up</source>
        <translation type="vanished">上移</translation>
    </message>
    <message>
        <source>Move this key database up in the list</source>
        <translation type="vanished">在清單中上移此金鑰資料庫</translation>
    </message>
    <message>
        <source>Move Down</source>
        <translation type="vanished">下移</translation>
    </message>
    <message>
        <source>Move this key database down in the list</source>
        <translation type="vanished">在清單中下移此金鑰資料庫</translation>
    </message>
    <message>
        <source>Move to Top</source>
        <translation type="vanished">移至頂端</translation>
    </message>
    <message>
        <source>Move this key database to the top of the list</source>
        <translation type="vanished">將此金鑰資料庫移至清單頂端</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="230"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="253"/>
        <source>Open</source>
        <translation>開啟</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="232"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="255"/>
        <source>Open this key database&apos;s folder in the file manager</source>
        <translation>在檔案管理員中開啟此金鑰資料庫的資料夾</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="233"/>
        <source>Edit</source>
        <translation>編輯</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="234"/>
        <source>Edit this key database</source>
        <translation>編輯此金鑰資料庫</translation>
    </message>
    <message>
        <source>Remove</source>
        <translation type="vanished">移除</translation>
    </message>
    <message>
        <source>Remove this key database from the list</source>
        <translation type="vanished">從清單中移除此金鑰資料庫</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="273"/>
        <source>Built-in Key Database</source>
        <translation>內建金鑰資料庫</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="275"/>
        <source>Key engine:</source>
        <translation>金鑰引擎：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="281"/>
        <source>Key engine for the built-in database</source>
        <translation>內建資料庫的金鑰引擎</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="285"/>
        <source>Applies only to the built-in database. Other databases always open with their own engine.</source>
        <translation>僅適用於內建資料庫。其他資料庫一律使用各自的引擎開啟。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="289"/>
        <source>Location:</source>
        <translation>位置：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="294"/>
        <source>Built-in key database location</source>
        <translation>內建金鑰資料庫位置</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="296"/>
        <source>Copy</source>
        <translation>複製</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="297"/>
        <source>Copy the full path</source>
        <translation>複製完整路徑</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="299"/>
        <source>Copy the built-in key database location</source>
        <translation>複製內建金鑰資料庫位置</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="305"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="799"/>
        <source>Default</source>
        <translation>預設</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="311"/>
        <source>Use the built-in key database as default</source>
        <translation>使用內建金鑰資料庫作為預設</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="315"/>
        <source>In Profile</source>
        <translation>設定檔內</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="317"/>
        <source>Local Only</source>
        <translation>僅限本機</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="319"/>
        <source>Recycle Bin</source>
        <translation>資源回收筒</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="325"/>
        <source>Key databases kept inside your profile</source>
        <translation>保留在您的設定檔中的金鑰資料庫</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="328"/>
        <source>Key databases removed from In Profile, with their keys still on this computer</source>
        <translation>已從「設定檔內」移除，但金鑰仍保留在此電腦上的金鑰資料庫</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="332"/>
        <source>Key databases outside your profile. They never go to the Recycle Bin.</source>
        <translation>設定檔之外的金鑰資料庫。它們永遠不會進入資源回收筒。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="336"/>
        <source>These folders are no longer referenced by the current configuration. Their keys are still stored on this computer.</source>
        <translation>目前的設定已不再參照這些資料夾。其金鑰仍保留在此電腦上。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="338"/>
        <source>Restore</source>
        <translation>還原</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="340"/>
        <source>Add this key database back to In Profile</source>
        <translation>將此金鑰資料庫加回「設定檔內」</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="341"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1689"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1698"/>
        <source>Delete Permanently</source>
        <translation>永久刪除</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="343"/>
        <source>Delete this folder and every key in it, now</source>
        <translation>立即刪除此資料夾及其中的所有金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="352"/>
        <source>Use the selected key database as default</source>
        <translation>使用所選金鑰資料庫作為預設</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="356"/>
        <source>Smart cards stay with the previous default database until GpgFrontend restarts. To move them sooner, apply this change, then use &quot;Restart All Gpg-Agents&quot; in the Smart Card Controller.</source>
        <translation>智慧卡會維持使用先前的預設資料庫，直到 GpgFrontend 重新啟動。若要提早移轉，請套用此變更，然後在智慧卡控制器中使用「重新啟動所有 Gpg-Agent」。</translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="674"/>
        <source>%1: %n operation(s)</source>
        <translation>
            <numerusform>%1：%n 個操作</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="716"/>
        <source>The OpenPGP engine on this computer does not report a key database, so there is no built-in one to use.</source>
        <translation>此電腦上的 OpenPGP 引擎未回報金鑰資料庫，因此沒有可使用的內建金鑰資料庫。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="728"/>
        <source>Always available on this computer, and always listed first.</source>
        <translation>在此電腦上永遠可用，且永遠列在最前面。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="729"/>
        <source>Always listed first. Never included in a profile package: whoever opens your profile elsewhere gets their own.</source>
        <translation>一律列在最前面。永遠不會包含在設定檔套件中：任何人在其他地方開啟您的設定檔時，都會取得自己的金鑰資料庫。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="743"/>
        <source>No engine in this build can open it.</source>
        <translation>此版本中沒有引擎可以開啟它。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1225"/>
        <source>A folder named &quot;%1&quot; already exists. It is in the Recycle Bin: restore it, or delete it permanently before adding a new one.</source>
        <translation>名為「%1」的資料夾已存在。它位於回收筒中：請先還原它，或在新增資料夾前將其永久刪除。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1379"/>
        <source>Remove &quot;%1&quot; from your key databases when you apply? Its folder and keys stay on this computer, in the Recycle Bin, where you can restore it.</source>
        <translation>套用時要從您的金鑰資料庫移除「%1」嗎？其資料夾與金鑰會留在這台電腦的回收筒中，您可以在那裡還原它。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1386"/>
        <source>Remove the reference to &quot;%1&quot; when you apply? Only the reference goes: its folder is not deleted, and does not go to the Recycle Bin.</source>
        <translation>套用時要移除對「%1」的參照嗎？只會移除參照：其資料夾不會被刪除，也不會移至回收筒。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1556"/>
        <source>Unknown</source>
        <translation>未知</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1561"/>
        <source>Neither engine&apos;s files are in this folder. You are asked which engine to open it with when you restore it.</source>
        <translation>此資料夾中沒有任一引擎的檔案。還原時會詢問您要用哪個引擎開啟它。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1599"/>
        <source>Key Database Name Taken</source>
        <translation>金鑰資料庫名稱已被使用</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1600"/>
        <source>A key database named &quot;%1&quot; is already in the list. Rename or remove that one first, then restore this folder.</source>
        <translation>清單中已有名為「%1」的金鑰資料庫。請先重新命名或移除該資料庫，然後再還原此資料夾。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1624"/>
        <source>Choose an Engine</source>
        <translation>選擇引擎</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1625"/>
        <source>GpgFrontend cannot tell which engine wrote &quot;%1&quot;. Open it with:</source>
        <translation>GpgFrontend 無法判斷「%1」是由哪個引擎寫入。請使用下列引擎開啟：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1637"/>
        <source>Engine Not Available</source>
        <translation>引擎無法使用</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1638"/>
        <source>&quot;%1&quot; was written by %2, which this build of GpgFrontend cannot open.</source>
        <translation>「%1」是由 %2 寫入，此版本的 GpgFrontend 無法開啟。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1690"/>
        <source>Delete &quot;%1&quot; and everything in it?</source>
        <translation>要刪除「%1」及其中的所有內容嗎？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1693"/>
        <source>All keys in this folder, including secret keys, are deleted immediately. This cannot be undone, and Cancel in Settings does not bring them back.</source>
        <translation>此資料夾中的所有金鑰（包括私鑰）會立即刪除。此操作無法復原，且在設定中按取消也不會將其還原。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1711"/>
        <source>Deleting Key Database Folder</source>
        <translation>正在刪除金鑰資料庫資料夾</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1738"/>
        <source>Key database folder deleted.</source>
        <translation>金鑰資料庫資料夾已刪除。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1742"/>
        <source>Folder Not Deleted</source>
        <translation>資料夾未刪除</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1743"/>
        <source>&quot;%1&quot; was only partly deleted.</source>
        <translation>「%1」只被部分刪除。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1744"/>
        <source>&quot;%1&quot; was not deleted.</source>
        <translation>「%1」未被刪除。</translation>
    </message>
    <message>
        <source>The specified key database path points to an existing file. Please specify a path that does not exist or points to a directory.</source>
        <translation type="vanished">指定的金鑰資料庫路徑指向一個現有的檔案。請指定一個不存在的路徑或指向目錄的路徑。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1233"/>
        <source>Failed to Create Key Database Directory</source>
        <translation>無法建立金鑰資料庫目錄</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1234"/>
        <source>GpgFrontend failed to create a directory at the specified key database path. Please check the path and your permissions.</source>
        <translation>GpgFrontend 無法在指定的金鑰資料庫路徑建立目錄。請檢查該路徑及您的權限。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1366"/>
        <source>GpgFrontend needs at least one key database, so the last one cannot be removed.</source>
        <translation>GpgFrontend 至少需要一個金鑰資料庫，因此無法移除最後一個。</translation>
    </message>
    <message>
        <source>Confirm Deletion</source>
        <translation type="vanished">確認刪除</translation>
    </message>
    <message>
        <source>Are you sure you want to remove the selected key database from the list?</source>
        <translation type="vanished">您確定要從清單中移除所選的金鑰資料庫嗎？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1638"/>
        <source>Removed from your key databases, and moved here when you press OK. Restore keeps it where it was.</source>
        <translation>已從您的金鑰資料庫移除，並會在您按下確定時移至此處。還原後會保留在原本的位置。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1796"/>
        <source>It is removed from your key databases now, without waiting for OK.</source>
        <translation>不需等待按下確定，現在就會從您的金鑰資料庫移除。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1815"/>
        <source>Your saved key database list could not be read. Press OK in Settings first, then delete &quot;%1&quot; from the Recycle Bin.</source>
        <translation>無法讀取您儲存的金鑰資料庫清單。請先在設定中按下確定，然後從回收筒刪除「%1」。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1867"/>
        <source>The current configuration still refers to this folder.</source>
        <translation>目前設定仍參照此資料夾。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::KeyDetailsDialog</name>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyDetailsDialog.cpp" line="73"/>
        <source>KeyPair</source>
        <translation>金鑰對</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyDetailsDialog.cpp" line="86"/>
        <source>UIDs</source>
        <translation>使用者 ID</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyDetailsDialog.cpp" line="92"/>
        <source>Photo IDs</source>
        <translation>照片 ID</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyDetailsDialog.cpp" line="97"/>
        <source>Keychain</source>
        <translation>金鑰環</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyDetailsDialog.cpp" line="100"/>
        <source>Operations</source>
        <translation>操作</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyDetailsDialog.cpp" line="140"/>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyDetailsDialog.cpp" line="145"/>
        <source>Key Details</source>
        <translation>金鑰詳細資訊</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::KeyGenProfileEditDialog</name>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenProfileEditDialog.cpp" line="53"/>
        <source>Add a subkey</source>
        <translation>新增子金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenProfileEditDialog.cpp" line="60"/>
        <source>New Profile</source>
        <translation>新增設定檔</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenProfileEditDialog.cpp" line="60"/>
        <source>Edit Profile</source>
        <translation>編輯設定檔</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenProfileEditDialog.cpp" line="72"/>
        <source>optional: what the profile is for</source>
        <translation>選填：此設定檔的用途</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenProfileEditDialog.cpp" line="86"/>
        <source>Name</source>
        <translation>名稱</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenProfileEditDialog.cpp" line="87"/>
        <source>Description</source>
        <translation>描述</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenProfileEditDialog.cpp" line="108"/>
        <source>Profile</source>
        <translation>設定檔</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenProfileEditDialog.cpp" line="109"/>
        <source>Primary key</source>
        <translation>主金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenProfileEditDialog.cpp" line="110"/>
        <source>Subkey</source>
        <translation>子金鑰</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::KeyGenerateDialog</name>
    <message>
        <source>Custom</source>
        <translation type="vanished">自訂</translation>
    </message>
    <message>
        <source>3 Months</source>
        <translation type="vanished">3 個月</translation>
    </message>
    <message>
        <source>6 Months</source>
        <translation type="vanished">6 個月</translation>
    </message>
    <message>
        <source>1 Year</source>
        <translation type="vanished">1 年</translation>
    </message>
    <message>
        <source>2 Years</source>
        <translation type="vanished">2 年</translation>
    </message>
    <message>
        <source>5 Years</source>
        <translation type="vanished">5 年</translation>
    </message>
    <message>
        <source>10 Years</source>
        <translation type="vanished">10 年</translation>
    </message>
    <message>
        <source>Non Expired</source>
        <translation type="vanished">永不過期</translation>
    </message>
    <message>
        <source>Primary Key Only</source>
        <translation type="vanished">僅主金鑰</translation>
    </message>
    <message>
        <source>Primary Key With Subkey</source>
        <translation type="vanished">主金鑰與子金鑰</translation>
    </message>
    <message>
        <source>Name</source>
        <translation type="vanished">姓名</translation>
    </message>
    <message>
        <source>Email</source>
        <translation type="vanished">電子郵件</translation>
    </message>
    <message>
        <source>Comment</source>
        <translation type="vanished">註釋</translation>
    </message>
    <message>
        <source>Key Database</source>
        <translation type="vanished">金鑰資料庫</translation>
    </message>
    <message>
        <source>Algorithm</source>
        <translation type="vanished">演算法</translation>
    </message>
    <message>
        <source>Combination</source>
        <translation type="vanished">組合</translation>
    </message>
    <message>
        <source>Profile</source>
        <translation type="vanished">設定檔</translation>
    </message>
    <message>
        <source>Validity Period</source>
        <translation type="vanished">有效期限</translation>
    </message>
    <message>
        <source>Save Profile</source>
        <translation type="vanished">儲存設定檔</translation>
    </message>
    <message>
        <source>Save current configuration as a new profile</source>
        <translation type="vanished">將目前設定儲存為新設定檔</translation>
    </message>
    <message>
        <source>Delete Profile</source>
        <translation type="vanished">刪除設定檔</translation>
    </message>
    <message>
        <source>Delete current selected profile</source>
        <translation type="vanished">刪除目前選取的設定檔</translation>
    </message>
    <message>
        <source>Basic</source>
        <translation type="vanished">基本</translation>
    </message>
    <message>
        <source>Save</source>
        <translation type="vanished">儲存</translation>
    </message>
    <message>
        <source>Delete</source>
        <translation type="vanished">刪除</translation>
    </message>
    <message>
        <source>Name must not be empty.</source>
        <translation type="vanished">名稱不得為空。</translation>
    </message>
    <message>
        <source>Reset To Default</source>
        <translation type="vanished">重設為預設值</translation>
    </message>
    <message>
        <source>Reset profile list to default configuration</source>
        <translation type="vanished">將設定檔列表重設為預設組態</translation>
    </message>
    <message>
        <source>Fill in a random anonymous identity (for throwaway or test keys)</source>
        <translation type="vanished">填入隨機匿名身份（用於一次性或測試金鑰）</translation>
    </message>
    <message>
        <source>Reset</source>
        <translation type="vanished">重設</translation>
    </message>
    <message>
        <source>Key Length</source>
        <translation type="vanished">金鑰長度</translation>
    </message>
    <message>
        <source>Second Algorithm</source>
        <translation type="vanished">第二演算法</translation>
    </message>
    <message>
        <source>Second Key Length</source>
        <translation type="vanished">第二金鑰長度</translation>
    </message>
    <message>
        <source>Key Format</source>
        <translation type="vanished">金鑰格式</translation>
    </message>
    <message>
        <source>Usage</source>
        <translation type="vanished">用途</translation>
    </message>
    <message>
        <source>v4 (Compatible)</source>
        <translation type="vanished">v4（相容）</translation>
    </message>
    <message>
        <source>v6 (Modern)</source>
        <translation type="vanished">v6（現代）</translation>
    </message>
    <message>
        <source>Encrypt</source>
        <translation type="vanished">加密</translation>
    </message>
    <message>
        <source>Sign</source>
        <translation type="vanished">簽章</translation>
    </message>
    <message>
        <source>Authentication</source>
        <translation type="vanished">驗證</translation>
    </message>
    <message>
        <source>No Passphrase</source>
        <translation type="vanished">無通行片語</translation>
    </message>
    <message>
        <source>Expire Date</source>
        <translation type="vanished">過期日期</translation>
    </message>
    <message>
        <source>Easy Mode</source>
        <translation type="vanished">簡易模式</translation>
    </message>
    <message>
        <source>Primary Key</source>
        <translation type="vanished">主金鑰</translation>
    </message>
    <message>
        <source>Subkey</source>
        <translation type="vanished">子金鑰</translation>
    </message>
    <message>
        <source>Generate</source>
        <translation type="vanished">產生</translation>
    </message>
    <message>
        <source>%1 Engine Version: %2</source>
        <translation type="vanished">%1 引擎版本：%2</translation>
    </message>
    <message>
        <source>If subkey is specified, it will be generated together with the primary key. Therefore, you may need to enter the passphrase additionally for the subkey generation.</source>
        <translation type="vanished">若指定了子金鑰，它將與主金鑰一併產生。因此，您可能需要額外輸入子金鑰產生的通行片語。</translation>
    </message>
    <message>
        <source>Supported Primary Key Algorithms: </source>
        <translation type="vanished">支援的主金鑰演算法：</translation>
    </message>
    <message>
        <source>Supported Subkey Algorithms: </source>
        <translation type="vanished">支援的子金鑰演算法：</translation>
    </message>
    <message>
        <source>Please select a key algorithm and configure the parameters as needed.</source>
        <translation type="vanished">請選擇金鑰演算法並根據需要配置參數。</translation>
    </message>
    <message>
        <source>Generate Key</source>
        <translation type="vanished">產生金鑰</translation>
    </message>
    <message>
        <source>Name must contain at least five characters.</source>
        <translation type="vanished">名稱必須至少包含五個字元。</translation>
    </message>
    <message>
        <source>Name and comment must not contain the characters &apos;(&apos;, &apos;)&apos;, &apos;&lt;&apos;, &apos;&gt;&apos; or control characters.</source>
        <translation type="vanished">名稱與註解不得包含 &apos;(&apos;, &apos;)&apos;, &apos;&lt;&apos;, &apos;&gt;&apos; 或控制字元。</translation>
    </message>
    <message>
        <source>Please give a valid email address.</source>
        <translation type="vanished">請提供有效的電子郵件地址。</translation>
    </message>
    <message>
        <source>Please give a valid primary key algorithm.</source>
        <translation type="vanished">請提供有效的主金鑰演算法。</translation>
    </message>
    <message>
        <source>Time to primary key expiration must not be less than 120 seconds.</source>
        <translation type="vanished">主金鑰到期時間不得少於 120 秒。</translation>
    </message>
    <message>
        <source>Please give a valid subkey algorithm.</source>
        <translation type="vanished">請提供有效的子金鑰演算法。</translation>
    </message>
    <message>
        <source>Time to subkey expiration must not be less than 120 seconds.</source>
        <translation type="vanished">子金鑰到期時間不得少於 120 秒。</translation>
    </message>
    <message>
        <source>Success</source>
        <translation type="vanished">成功</translation>
    </message>
    <message>
        <source>Key generation completed successfully.</source>
        <translation type="vanished">金鑰生成成功。</translation>
    </message>
    <message>
        <source>Error</source>
        <translation type="vanished">錯誤</translation>
    </message>
    <message>
        <source>Unknown error occurred</source>
        <translation type="vanished">發生未知錯誤</translation>
    </message>
    <message>
        <source>Generating</source>
        <translation type="vanished">產生中</translation>
    </message>
    <message>
        <source>ECC</source>
        <translation type="vanished">ECC</translation>
    </message>
    <message>
        <source>Post-Quantum</source>
        <translation type="vanished">後量子</translation>
    </message>
    <message>
        <source>Please enter profile name:</source>
        <translation type="vanished">請輸入設定檔名稱：</translation>
    </message>
    <message>
        <source>Notice</source>
        <translation type="vanished">注意</translation>
    </message>
    <message>
        <source>Profile was not saved: Name cannot be empty.</source>
        <translation type="vanished">設定檔未儲存：名稱不能為空。</translation>
    </message>
    <message>
        <source>The profile name &apos;Custom&apos; is reserved. Please choose another name.</source>
        <translation type="vanished">設定檔名稱「Custom」已被保留。請選擇其他名稱。</translation>
    </message>
    <message>
        <source>Profile was not saved: Name cannot be longer than %1 characters.</source>
        <translation type="vanished">設定檔未儲存：名稱長度不能超過 %1 個字元。</translation>
    </message>
    <message>
        <source>Profile was not saved: Name already exists.</source>
        <translation type="vanished">設定檔未儲存：名稱已存在。</translation>
    </message>
    <message>
        <source>The &apos;Custom&apos; profile cannot be deleted.</source>
        <translation type="vanished">無法刪除「Custom」設定檔。</translation>
    </message>
    <message>
        <source>Selected profile does not exist.</source>
        <translation type="vanished">選取的設定檔不存在。</translation>
    </message>
    <message>
        <source>Are you sure you want to delete the profile &apos;%1&apos;?</source>
        <translation type="vanished">您確定要刪除設定檔「%1」嗎？</translation>
    </message>
    <message>
        <source>Are you sure you want to reset the easy profile configuration to default? This action cannot be undone.</source>
        <translation type="vanished">您確定要將簡易設定檔配置重設為預設值嗎？此動作無法復原。</translation>
    </message>
    <message>
        <source>Post-quantum algorithms require the v6 key format.</source>
        <translation type="vanished">後量子演算法需要使用 v6 金鑰格式。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::KeyGenerateWizard</name>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="75"/>
        <source>Generate</source>
        <translation>產生</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="90"/>
        <source>Generate Key</source>
        <translation>產生金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="139"/>
        <source>Who is this key for? Others see this name and address when they look up your key.</source>
        <translation>這把金鑰是要給誰的？其他人查詢你的金鑰時，會看到這個名稱與地址。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="146"/>
        <source>for example: Alex Doe</source>
        <translation>例如：Alex Doe</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="149"/>
        <source>optional: alex@example.com</source>
        <translation>選填：alex@example.com</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="152"/>
        <source>optional: Work</source>
        <translation>選填：工作</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="171"/>
        <source>Name</source>
        <translation>名稱</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="172"/>
        <source>Email</source>
        <translation>電子郵件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="173"/>
        <source>Comment</source>
        <translation>註解</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="179"/>
        <source>Fill In Anonymously</source>
        <translation>匿名填寫</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="183"/>
        <source>Makes up a name and an address that reach nobody, from the pattern in Settings.</source>
        <translation>依照設定中的樣式，虛構一個無人能聯絡到的名稱與地址。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="214"/>
        <source>The key is saved in the key database &quot;%1&quot;.</source>
        <translation>金鑰會儲存在金鑰資料庫「%1」中。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="229"/>
        <source>Choose what kind of key to make. If you are unsure, keep the recommended one.</source>
        <translation>選擇要建立的金鑰類型。若不確定，請保留建議的選項。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="243"/>
        <source>Recommended</source>
        <translation>建議</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="260"/>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="600"/>
        <source>Choose…</source>
        <translation>選擇…</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="278"/>
        <source>ECC</source>
        <translation>ECC</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="279"/>
        <source>Post-Quantum</source>
        <translation>後量子</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="285"/>
        <source>Other profile</source>
        <translation>其他設定檔</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="288"/>
        <source>Profiles are kept in Settings, under Key Generation. For every choice by hand, turn on Expert Mode.</source>
        <translation>設定檔儲存在「設定」的「金鑰產生」下。若要逐項手動選擇，請開啟專家模式。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="292"/>
        <source>Advanced options</source>
        <translation>進階選項</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="328"/>
        <source>Choose every algorithm, key length, usage and expiry yourself, or start from a profile and change what you need.</source>
        <translation>自行選擇所有演算法、金鑰長度、用途與到期時間，或從設定檔開始並修改所需項目。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="337"/>
        <source>Custom</source>
        <translation>自訂</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="346"/>
        <source>Start from</source>
        <translation>起始自</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="357"/>
        <source>Primary key</source>
        <translation>主金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="369"/>
        <source>v4 (Compatible)</source>
        <translation>v4（相容）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="370"/>
        <source>v6 (Modern)</source>
        <translation>v6（現代）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="371"/>
        <source>Key format</source>
        <translation>金鑰格式</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="376"/>
        <source>Add a subkey</source>
        <translation>新增子金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="382"/>
        <source>A separate key under the primary one, usually for encryption, so it can be replaced without changing your identity.</source>
        <translation>附屬於主金鑰的獨立金鑰，通常用於加密，可在不變更身分的情況下替換。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="392"/>
        <source>Save as Profile…</source>
        <translation>儲存為設定檔…</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="421"/>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="425"/>
        <source>Expert Mode</source>
        <translation>專家模式</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="423"/>
        <source>Choose every algorithm, key length, usage and expiry yourself.</source>
        <translation>自行選擇所有演算法、金鑰長度、用途與到期時間。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="477"/>
        <source>Decide how long the key is valid and how its secret part is protected.</source>
        <translation>決定金鑰的有效期限，以及其私密部分要如何保護。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="487"/>
        <source>A key that expires stops being usable on its own if you lose it. You can extend it at any time before then.</source>
        <translation>會到期的金鑰一旦遺失，就無法再自行使用。您可以在到期前隨時延長。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="490"/>
        <source>Valid for</source>
        <translation>有效期限</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="497"/>
        <source>Protect the secret key with a passphrase</source>
        <translation>使用通關片語保護私鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="503"/>
        <source>GnuPG asks for the passphrase in a window of its own while the key is generated.</source>
        <translation>產生金鑰時，GnuPG 會在其專屬視窗中要求輸入通關片語。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="505"/>
        <source>You are asked for the passphrase while the key is generated.</source>
        <translation>產生金鑰時，系統會要求您輸入通關片語。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="509"/>
        <source>With a subkey it may be asked for twice: once for each key.</source>
        <translation>若包含子金鑰，可能會要求輸入兩次：每個金鑰各一次。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="516"/>
        <source>Without a passphrase, anyone who obtains the secret key file can sign and decrypt as you.</source>
        <translation>若未設定通關片語，任何取得私鑰檔案的人都能以您的身分簽署與解密。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="519"/>
        <source>Protection</source>
        <translation>保護</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="542"/>
        <source>Check the details, then generate the key.</source>
        <translation>確認詳細資料後，再產生金鑰。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="633"/>
        <source>Custom (Expert Mode)</source>
        <translation>自訂（專家模式）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="683"/>
        <source>Post-quantum algorithms require the v6 key format.</source>
        <translation>後量子演算法需要 v6 金鑰格式。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="700"/>
        <source>Save as Profile</source>
        <translation>儲存為設定檔</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="701"/>
        <source>A name for these choices, to find them again in the profile list:</source>
        <translation>為這些選擇取個名稱，以便在設定檔清單中再次找到：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="707"/>
        <source>Profile Not Saved</source>
        <translation>設定檔未儲存</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::KeyGenerationTab</name>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="138"/>
        <source>&amp;New…</source>
        <translation>新增(&amp;N)…</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="139"/>
        <source>&amp;Edit…</source>
        <translation>編輯(&amp;E)…</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="140"/>
        <source>D&amp;uplicate</source>
        <translation>複製(&amp;U)</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="141"/>
        <source>Set as &amp;Default</source>
        <translation>設為預設(&amp;D)</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="142"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="720"/>
        <source>&amp;Hide</source>
        <translation>隱藏(&amp;H)</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="143"/>
        <source>De&amp;lete</source>
        <translation>刪除(&amp;L)</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="144"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="352"/>
        <source>Move Up</source>
        <translation>上移</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="145"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="356"/>
        <source>Move Down</source>
        <translation>下移</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="150"/>
        <source>Quick Generate</source>
        <translation>快速產生</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="151"/>
        <source>Profiles</source>
        <translation>設定檔</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="180"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="186"/>
        <source>Default key profile</source>
        <translation>預設金鑰設定檔</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="189"/>
        <source>Preselected in the key generation wizard and used by Quick Generate.</source>
        <translation>在金鑰產生精靈中預先選取，並由快速產生使用。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="199"/>
        <source>Quick Generate identity</source>
        <translation>快速產生身分</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="218"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="219"/>
        <source>optional</source>
        <translation>選填</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="223"/>
        <source>&amp;Name pattern:</source>
        <translation>&amp;名稱模式：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="225"/>
        <source>&amp;Email pattern:</source>
        <translation>&amp;電子郵件模式：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="227"/>
        <source>C&amp;omment pattern:</source>
        <translation>註&amp;解模式：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="243"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="244"/>
        <source>Generate another example</source>
        <translation>產生另一個範例</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="247"/>
        <source>Preview:</source>
        <translation>預覽：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="257"/>
        <source>Placeholders</source>
        <translation>預留位置</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="264"/>
        <source>Restore Default Patterns</source>
        <translation>還原預設模式</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="267"/>
        <source>Puts the name, email and comment patterns back as they were. The default key profile and the profiles are not changed.</source>
        <translation>將名稱、電子郵件與註解模式還原成原本的內容。預設金鑰設定檔與各設定檔不會變更。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="345"/>
        <source>More</source>
        <translation>更多</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="346"/>
        <source>More actions for the selected profile</source>
        <translation>所選設定檔的更多動作</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="373"/>
        <source>Profile</source>
        <translation>設定檔</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="373"/>
        <source>Status</source>
        <translation>狀態</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="425"/>
        <source>Signing:</source>
        <translation>簽署：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="426"/>
        <source>Encryption:</source>
        <translation>加密：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="427"/>
        <source>Valid for:</source>
        <translation>有效期限：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="428"/>
        <source>Availability:</source>
        <translation>可用性：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="442"/>
        <source>Selected profile</source>
        <translation>已選取的設定檔</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="454"/>
        <source>Restore Built-in Profiles…</source>
        <translation>還原內建設定檔…</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="457"/>
        <source>Adds back the profiles GpgFrontend comes with that are missing. Your own profiles, and changes to the built-in ones, are kept.</source>
        <translation>將 GpgFrontend 隨附但缺少的設定檔加回來。您自己的設定檔，以及對內建設定檔所做的變更，都會保留。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="600"/>
        <source>Default</source>
        <translation>預設</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="601"/>
        <source>Hidden</source>
        <translation>隱藏</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="602"/>
        <source>Unavailable</source>
        <translation>無法使用</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="603"/>
        <source>Offered</source>
        <translation>提供</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="649"/>
        <source>&quot;%1&quot; cannot be made in the current key database or is hidden, so Quick Generate will ask before using another.</source>
        <translation>「%1」無法在目前的金鑰資料庫中建立，或已被隱藏，因此快速產生會先詢問再使用其他項目。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="669"/>
        <source>Move Up (Alt+Up)</source>
        <translation>上移 (Alt+Up)</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="670"/>
        <source>Move Down (Alt+Down)</source>
        <translation>下移 (Alt+Down)</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="695"/>
        <source>%1 %2 cannot generate %3.</source>
        <translation>%1 %2 無法產生 %3。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="700"/>
        <source>Hidden by you, and not available here: %1</source>
        <translation>已被您隱藏，且此處無法使用：%1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="701"/>
        <source>Not available here: %1</source>
        <translation>此處無法使用：%1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="703"/>
        <source>Hidden by you; it could be made here.</source>
        <translation>已被您隱藏；但可在此建立。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="705"/>
        <source>Offered in the wizard under Advanced options.</source>
        <translation>於精靈的「進階」選項中提供。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="709"/>
        <source>Offered in the wizard as &quot;%1&quot;.</source>
        <translation>於精靈中以「%1」提供。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="714"/>
        <source>The default. %1</source>
        <translation>預設。%1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="720"/>
        <source>&amp;Show</source>
        <translation>&amp;顯示</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="726"/>
        <source>This is the default profile. Choose another default first.</source>
        <translation>這是預設設定檔。請先選擇其他預設設定檔。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="741"/>
        <source>The current key database cannot make this profile, so it cannot be edited here.</source>
        <translation>目前的金鑰資料庫無法建立此設定檔，因此無法在此編輯。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="747"/>
        <source>This is already the default.</source>
        <translation>這已經是預設設定檔。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="750"/>
        <source>Only a profile the wizard offers can be the default.</source>
        <translation>只有精靈提供的設定檔才能設為預設。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="768"/>
        <source>Addresses made with {tld} end in a reserved domain (.test, .example or .invalid): no mail can reach them.</source>
        <translation>使用 {tld} 建立的地址會以保留網域結尾（.test、.example 或 .invalid）：郵件無法送達。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="774"/>
        <source>No example: a pattern above has a problem.</source>
        <translation>沒有範例：上方的模式有問題。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="890"/>
        <source>Delete Profile</source>
        <translation>刪除設定檔</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="891"/>
        <source>Delete the profile &quot;%1&quot;? Keys made with it are not affected.</source>
        <translation>要刪除設定檔「%1」嗎？使用它建立的金鑰不受影響。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="923"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="928"/>
        <source>Restore Defaults</source>
        <translation>還原預設值</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="924"/>
        <source>Every profile GpgFrontend comes with is already in the list.</source>
        <translation>GpgFrontend 內建的每個設定檔都已在清單中。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="930"/>
        <source>Add back 1 missing built-in profile? Your own profiles stay as they are.</source>
        <translation>要加回 1 個缺少的內建設定檔嗎？您自己的設定檔會保持不變。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="932"/>
        <source>Add back %1 missing built-in profiles? Your own profiles stay as they are.</source>
        <translation>要加回 %1 個缺少的內建設定檔嗎？您自己的設定檔會保持不變。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::KeyGroupCreationDialog</name>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupCreationDialog.cpp" line="103"/>
        <source>Create</source>
        <translation>建立</translation>
    </message>
    <message>
        <source>A Key Group is a collection of keys. It allows you to encrypt data for multiple recipients at once by grouping their public keys together.</source>
        <translation type="vanished">金鑰群組是金鑰的集合。它允許您透過將多個收件人的公開金鑰分組，一次性為他們加密資料。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupCreationDialog.cpp" line="58"/>
        <source>Engineering Team</source>
        <translation>工程團隊</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupCreationDialog.cpp" line="61"/>
        <location filename="../../../../src/ui/dialog/KeyGroupCreationDialog.cpp" line="64"/>
        <source>Optional</source>
        <translation>選填</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupCreationDialog.cpp" line="66"/>
        <source>Create a Key Group</source>
        <translation>建立金鑰群組</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupCreationDialog.cpp" line="72"/>
        <source>Encrypting to a key group encrypts to every key it contains.</source>
        <translation>對金鑰群組加密會對其包含的每個金鑰進行加密。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupCreationDialog.cpp" line="92"/>
        <source>Name</source>
        <translation>名稱</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupCreationDialog.cpp" line="94"/>
        <source>Email</source>
        <translation>電子郵件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupCreationDialog.cpp" line="96"/>
        <source>Comment</source>
        <translation>備註</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupCreationDialog.cpp" line="104"/>
        <source>Cancel</source>
        <translation>取消</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupCreationDialog.cpp" line="52"/>
        <source>New Key Group</source>
        <translation>新增金鑰群組</translation>
    </message>
    <message>
        <source>Name must contain at least five characters.</source>
        <translation type="vanished">名稱必須至少包含五個字元。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::KeyGroupEditDialog</name>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupEditDialog.cpp" line="44"/>
        <source>Edit Key Group</source>
        <translation>編輯金鑰群組</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupEditDialog.cpp" line="52"/>
        <source>Edit Key Group Details</source>
        <translation>編輯金鑰群組詳細資訊</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupEditDialog.cpp" line="58"/>
        <source>These details only name the group. Changing them does not affect which keys belong to it.</source>
        <translation>這些詳細資訊僅為群組命名。修改它們不會影響哪些金鑰屬於該群組。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupEditDialog.cpp" line="75"/>
        <source>Name</source>
        <translation>名稱</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupEditDialog.cpp" line="77"/>
        <source>Email</source>
        <translation>電子郵件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupEditDialog.cpp" line="79"/>
        <source>Comment</source>
        <translation>註解</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupEditDialog.cpp" line="86"/>
        <source>Save</source>
        <translation>儲存</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupEditDialog.cpp" line="87"/>
        <source>Cancel</source>
        <translation>取消</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::KeyGroupManageDialog</name>
    <message>
        <source>Key Group</source>
        <translation type="vanished">金鑰群組</translation>
    </message>
    <message>
        <source>Default</source>
        <translation type="vanished">預設</translation>
    </message>
    <message>
        <source>Key(s) in Key Group: </source>
        <translation type="vanished">金鑰群組中的金鑰：</translation>
    </message>
    <message>
        <source>Key(s) in Key Database: </source>
        <translation type="vanished">金鑰資料庫中的金鑰：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupManageDialog.cpp" line="100"/>
        <source>Key Group Management</source>
        <translation>金鑰群組管理</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupManageDialog.cpp" line="130"/>
        <source>Encrypting to this group encrypts to every key it contains, including the members of any group nested inside it.</source>
        <translation>對此群組加密會對其包含的每一把金鑰加密，包括其中任何巢狀群組的成員。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupManageDialog.cpp" line="140"/>
        <source>Close</source>
        <translation>關閉</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupManageDialog.cpp" line="179"/>
        <source>Edit…</source>
        <translation>編輯…</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupManageDialog.cpp" line="181"/>
        <source>Change the name, email and comment of this key group.</source>
        <translation>變更此金鑰群組的名稱、電子郵件和註解。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupManageDialog.cpp" line="187"/>
        <source>Delete Group…</source>
        <translation>刪除群組…</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupManageDialog.cpp" line="189"/>
        <source>Delete this key group. The keys in it are not touched.</source>
        <translation>刪除此金鑰群組。其中的金鑰不受影響。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupManageDialog.cpp" line="213"/>
        <source>Filter members</source>
        <translation>篩選成員</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupManageDialog.cpp" line="241"/>
        <source>This group has no members yet.

Check keys on the right and press Add.</source>
        <translation>此群組尚無成員。

勾選右側的金鑰，然後按「新增」。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupManageDialog.cpp" line="269"/>
        <source>Members</source>
        <translation>成員</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupManageDialog.cpp" line="284"/>
        <source>Add</source>
        <translation>新增</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupManageDialog.cpp" line="287"/>
        <source>Add the keys checked on the right to this group.</source>
        <translation>將右側勾選的金鑰加入此群組。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupManageDialog.cpp" line="292"/>
        <source>Remove</source>
        <translation>移除</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupManageDialog.cpp" line="295"/>
        <source>Remove the members checked on the left from this group.</source>
        <translation>從左側勾選的成員中將此成員從群組移除。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupManageDialog.cpp" line="324"/>
        <source>Available</source>
        <translation>可用</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupManageDialog.cpp" line="348"/>
        <source>Every key that can be added is already in this group.</source>
        <translation>所有可加入的金鑰已在該群組中。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupManageDialog.cpp" line="356"/>
        <source>Available Keys</source>
        <translation>可用金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupManageDialog.cpp" line="423"/>
        <source>created %1</source>
        <translation>建立於 %1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupManageDialog.cpp" line="477"/>
        <location filename="../../../../src/ui/dialog/KeyGroupManageDialog.cpp" line="498"/>
        <location filename="../../../../src/ui/dialog/KeyGroupManageDialog.cpp" line="626"/>
        <source>Some Keys Failed</source>
        <translation>部分金鑰失敗</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupManageDialog.cpp" line="478"/>
        <source>Some keys could not be added to the group:
%1</source>
        <translation>部分金鑰無法加入群組：
%1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupManageDialog.cpp" line="499"/>
        <location filename="../../../../src/ui/dialog/KeyGroupManageDialog.cpp" line="627"/>
        <source>Some keys could not be removed from the group:
%1</source>
        <translation>部分金鑰無法從群組中移除：
%1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupManageDialog.cpp" line="534"/>
        <source>Update Failed</source>
        <translation>更新失敗</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupManageDialog.cpp" line="535"/>
        <source>This key group could not be updated.</source>
        <translation>此金鑰群組無法更新。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupManageDialog.cpp" line="560"/>
        <source>Delete Key Group</source>
        <translation>刪除金鑰群組</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupManageDialog.cpp" line="573"/>
        <source>Delete Failed</source>
        <translation>刪除失敗</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupManageDialog.cpp" line="574"/>
        <source>This key group could not be deleted.</source>
        <translation>此金鑰群組無法刪除。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupManageDialog.cpp" line="618"/>
        <source>Remove from Group</source>
        <translation>從群組移除</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupManageDialog.cpp" line="633"/>
        <source>Manage Group…</source>
        <translation>管理群組…</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupManageDialog.cpp" line="638"/>
        <source>Key Details…</source>
        <translation>金鑰詳細資訊…</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupManageDialog.cpp" line="661"/>
        <source>This Key Group contains some invalid keys:

%1

These keys are no longer available. Do you want to remove them from the group?</source>
        <translation>此金鑰群組包含一些無效金鑰：

%1

這些金鑰已無法使用。您想要將它們從群組中移除嗎？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupManageDialog.cpp" line="667"/>
        <source>Invalid Keys in Group</source>
        <translation>群組中的無效金鑰</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::KeyGroupMetadataRules</name>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupMetadataRules.cpp" line="68"/>
        <source>Name must contain at least five characters.</source>
        <translation>名稱必須至少包含五個字符。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupMetadataRules.cpp" line="73"/>
        <source>Email does not look like an address. Leave it empty if the group has none.</source>
        <translation>電子郵件看起來不像地址。如果群組沒有電子郵件，請留空。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupMetadataRules.cpp" line="85"/>
        <source>This group is empty.</source>
        <translation>此群組是空的。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupMetadataRules.cpp" line="95"/>
        <source>1 key</source>
        <translation>1 金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupMetadataRules.cpp" line="97"/>
        <source>%1 keys</source>
        <translation>%1 金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupMetadataRules.cpp" line="102"/>
        <source>1 nested group</source>
        <translation>1 嵌套群組</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupMetadataRules.cpp" line="105"/>
        <source>%1 nested groups</source>
        <translation>%1 嵌套群組</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupMetadataRules.cpp" line="111"/>
        <source> and </source>
        <translation> 和 </translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupMetadataRules.cpp" line="115"/>
        <source>Contains %1.</source>
        <translation>包含 %1。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupMetadataRules.cpp" line="121"/>
        <source>1 member is no longer in your keyring.</source>
        <translation>1 個成員不再位於您的金鑰環中。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupMetadataRules.cpp" line="124"/>
        <source>%1 members are no longer in your keyring.</source>
        <translation>%1 個成員不再位於您的金鑰環中。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupMetadataRules.cpp" line="137"/>
        <source>1 checked key will be added to this group.</source>
        <translation>1 個勾選的金鑰將被新增至此群組。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupMetadataRules.cpp" line="140"/>
        <source>%1 checked keys will be added to this group.</source>
        <translation>已選取 %1 個金鑰將加入此群組。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupMetadataRules.cpp" line="148"/>
        <source>Delete the key group &quot;%1&quot;?

The group is removed. The keys in it are not touched and stay in your keyring.</source>
        <translation>刪除金鑰群組「%1」？

群組將被移除，但其中的金鑰不受影響，仍會留在您的金鑰環中。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupMetadataRules.cpp" line="156"/>
        <source>It is also a member of: %1. Those groups will lose it.</source>
        <translation>它亦為 %1 的成員。這些群組將失去該金鑰。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::KeyImportDetailDialog</name>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyImportDetailDialog.cpp" line="52"/>
        <location filename="../../../../src/ui/dialog/import_export/KeyImportDetailDialog.cpp" line="73"/>
        <source>Key Import Details</source>
        <translation>金鑰匯入詳情</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyImportDetailDialog.cpp" line="53"/>
        <source>No keys found to import</source>
        <translation>未找到可匯入的金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyImportDetailDialog.cpp" line="168"/>
        <location filename="../../../../src/ui/dialog/import_export/KeyImportDetailDialog.cpp" line="182"/>
        <source>Considered</source>
        <translation>已考慮</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyImportDetailDialog.cpp" line="169"/>
        <source>Imported</source>
        <translation>已匯入</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyImportDetailDialog.cpp" line="171"/>
        <source>Not Imported</source>
        <translation>未匯入</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyImportDetailDialog.cpp" line="175"/>
        <source>New Revocations</source>
        <translation>新撤銷憑證</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyImportDetailDialog.cpp" line="221"/>
        <source>Name</source>
        <translation>名稱</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyImportDetailDialog.cpp" line="221"/>
        <source>Email</source>
        <translation>電子郵件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyImportDetailDialog.cpp" line="221"/>
        <source>Status</source>
        <translation>狀態</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyImportDetailDialog.cpp" line="222"/>
        <source>Fingerprint</source>
        <translation>指紋</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyImportDetailDialog.cpp" line="266"/>
        <source>Private</source>
        <translation>私密金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyImportDetailDialog.cpp" line="269"/>
        <source>Public</source>
        <translation>公開金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyImportDetailDialog.cpp" line="170"/>
        <location filename="../../../../src/ui/dialog/import_export/KeyImportDetailDialog.cpp" line="272"/>
        <source>Unchanged</source>
        <translation>未變更</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyImportDetailDialog.cpp" line="110"/>
        <source>Import Completed with Issues</source>
        <translation>匯入完成但存在問題</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyImportDetailDialog.cpp" line="111"/>
        <source>%1 of %2 key(s) could not be imported.</source>
        <translation>有 %1 個金鑰（共 %2 個）無法匯入。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyImportDetailDialog.cpp" line="116"/>
        <source>Import Successful</source>
        <translation>匯入成功</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyImportDetailDialog.cpp" line="118"/>
        <source>Successfully processed %1 key(s).</source>
        <translation>已成功處理 %1 個金鑰。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyImportDetailDialog.cpp" line="120"/>
        <source>Nothing to Import</source>
        <translation>無需匯入</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyImportDetailDialog.cpp" line="122"/>
        <source>All %1 key(s) are already up to date.</source>
        <translation>所有 %1 個金鑰皆已為最新狀態。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyImportDetailDialog.cpp" line="150"/>
        <source>Summary</source>
        <translation>匯入摘要</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyImportDetailDialog.cpp" line="172"/>
        <source>Private Keys Read</source>
        <translation>私密金鑰已讀取</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyImportDetailDialog.cpp" line="173"/>
        <source>Private Keys Imported</source>
        <translation>私密金鑰已匯入</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyImportDetailDialog.cpp" line="174"/>
        <source>Private Keys Unchanged</source>
        <translation>私密金鑰未變更</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyImportDetailDialog.cpp" line="275"/>
        <source>New Key</source>
        <translation>新金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyImportDetailDialog.cpp" line="278"/>
        <source>New Subkey</source>
        <translation>新子金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyImportDetailDialog.cpp" line="282"/>
        <source>New Signature</source>
        <translation>新簽章</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyImportDetailDialog.cpp" line="286"/>
        <source>New UID</source>
        <translation>新使用者 ID</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyImportDetailDialog.cpp" line="149"/>
        <source>%1 of %2 key(s) carried more signatures than are checked; those past the limit were not imported.</source>
        <translation>%2 個金鑰中有 %1 個的簽章數超過檢查上限；超出上限的簽章未匯入。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyImportDetailDialog.cpp" line="231"/>
        <source>Signature Check Limit Reached</source>
        <translation>已達簽章檢查上限</translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/dialog/import_export/KeyImportDetailDialog.cpp" line="180"/>
        <source>%1 of %n key(s) could not be imported.</source>
        <translation>
            <numerusform>有 %1 個金鑰（共 %n 個）無法匯入。</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/dialog/import_export/KeyImportDetailDialog.cpp" line="185"/>
        <source>%1 of %n key(s) carried more signatures than are checked; those past the limit were not imported.</source>
        <translation>
            <numerusform>%n 個金鑰中有 %1 個的簽章數超過檢查上限；超出上限的簽章未匯入。</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/dialog/import_export/KeyImportDetailDialog.cpp" line="192"/>
        <source>Successfully processed %n key(s).</source>
        <translation>
            <numerusform>已成功處理 %n 個金鑰。</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/dialog/import_export/KeyImportDetailDialog.cpp" line="195"/>
        <source>All %n key(s) are already up to date.</source>
        <translation>
            <numerusform>所有 %n 個金鑰皆已為最新狀態。</numerusform>
        </translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::KeyList</name>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="671"/>
        <source>Refresh</source>
        <translation>重新整理</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="673"/>
        <source>Refresh the key list to synchronize changes.</source>
        <translation>重新整理金鑰列表以同步變更。</translation>
    </message>
    <message>
        <source>Sync Public Key</source>
        <translation type="vanished">同步公開金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="835"/>
        <source>Key ID</source>
        <translation>金鑰 ID</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="837"/>
        <source>Algorithm</source>
        <translation>演算法</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="843"/>
        <source>Owner Trust</source>
        <translation>擁有者信任</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="839"/>
        <source>Create Date</source>
        <translation>建立日期</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="847"/>
        <source>Comment</source>
        <translation>註解</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="687"/>
        <source>New Key Group</source>
        <translation>新增金鑰群組</translation>
    </message>
    <message>
        <source>Key Databases</source>
        <translation type="vanished">金鑰資料庫</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="1643"/>
        <source>Refreshing Key List...</source>
        <translation>正在重新整理金鑰列表...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="1700"/>
        <source>Import Keys</source>
        <translation>匯入金鑰</translation>
    </message>
    <message>
        <source>Sync public keys with the default keyserver.</source>
        <translation type="vanished">與預設金鑰伺服器同步公開金鑰。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="400"/>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="1513"/>
        <source>New Category...</source>
        <translation>新增類別...</translation>
    </message>
    <message>
        <source>Sync public keys with the key server configured as the default.</source>
        <translation type="vanished">與預設金鑰伺服器同步公鑰。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="675"/>
        <source>Uncheck All</source>
        <translation>取消全選</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="676"/>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="1015"/>
        <source>Uncheck all keys in the current tab.</source>
        <translation>取消選取目前分頁中的所有金鑰。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="678"/>
        <source>Check All</source>
        <translation>全選</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="679"/>
        <source>Check all keys in the current tab.</source>
        <translation>選取目前分頁中的所有金鑰。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="682"/>
        <source>Search keys by user ID, key ID, fingerprint...</source>
        <translation>透過使用者 ID、金鑰 ID、指紋搜尋金鑰...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="684"/>
        <source>Columns</source>
        <translation>欄位</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="685"/>
        <source>Choose visible key table columns.</source>
        <translation>選擇金鑰表格中要顯示的欄位。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="689"/>
        <source>Create a key group from checked encryption-capable keys.</source>
        <translation>從已勾選且可用於加密的金鑰建立金鑰群組。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="802"/>
        <source>Switch between key databases.</source>
        <translation>切換金鑰資料庫。</translation>
    </message>
    <message>
        <source>Channel %1</source>
        <translation type="vanished">通道 %1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="783"/>
        <source>No key database available</source>
        <translation>無可用的金鑰資料庫</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="792"/>
        <source>Key Database</source>
        <translation>金鑰資料庫</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="803"/>
        <source>Click to switch key databases.</source>
        <translation>按一下以切換金鑰資料庫。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="841"/>
        <source>Expire Date</source>
        <translation>到期日期</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="845"/>
        <source>Subkeys</source>
        <translation>子金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="849"/>
        <source>Status</source>
        <translation>狀態</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="853"/>
        <source>No optional columns</source>
        <translation>無可選欄位</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="858"/>
        <source>Reset Column Widths</source>
        <translation>重設欄位寬度</translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="1017"/>
        <source>%n key(s) checked</source>
        <translation>
            <numerusform>已勾選 %n 個金鑰</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="1025"/>
        <source>%n of them are not shown by the current category or search filter.</source>
        <translation>
            <numerusform>%n 個因目前分類或搜尋篩選而未顯示。</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="1130"/>
        <source>The key database &quot;%1&quot; is no longer available; showing the default one.</source>
        <translation>金鑰資料庫「%1」已無法使用，改為顯示預設資料庫。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="1441"/>
        <source>Delete Category</source>
        <translation>刪除分類</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="1442"/>
        <source>Delete category &quot;%1&quot;? This removes the grouping only; the keys themselves are not affected.</source>
        <translation>刪除類別「%1」？此操作僅移除分組，金鑰本身不受影響。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="1519"/>
        <source>Set Colour...</source>
        <translation>設定顏色...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="1523"/>
        <source>Reset Colour</source>
        <translation>重設顏色</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="1534"/>
        <source>Edit Category...</source>
        <translation>編輯類別...</translation>
    </message>
    <message>
        <source>Rename Category...</source>
        <translation type="vanished">重新命名類別...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="1538"/>
        <source>Delete Category...</source>
        <translation>刪除類別...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="1555"/>
        <source>Choose Category Colour</source>
        <translation>選擇類別顏色</translation>
    </message>
    <message>
        <source>New Category</source>
        <translation type="vanished">新增類別</translation>
    </message>
    <message>
        <source>Category name:</source>
        <translation type="vanished">類別名稱：</translation>
    </message>
    <message>
        <source>Category Colour (optional)</source>
        <translation type="vanished">類別顏色（選填）</translation>
    </message>
    <message>
        <source>Rename Category</source>
        <translation type="vanished">重新命名類別</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="1648"/>
        <source>Key List Refreshed.</source>
        <translation>金鑰列表已重新整理。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="1702"/>
        <source>You&apos;ve dropped something on the key list.
GpgFrontend will now try to import key(s).</source>
        <translation>您已將項目拖放至金鑰列表。
GpgFrontend 現在將嘗試匯入金鑰。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="1707"/>
        <source>Ask before importing keys next time.</source>
        <translation>下次匯入金鑰前先詢問。</translation>
    </message>
    <message>
        <source>The key has been updated</source>
        <translation type="vanished">金鑰已更新</translation>
    </message>
    <message>
        <source>No need to update the key</source>
        <translation type="vanished">無需更新金鑰</translation>
    </message>
    <message>
        <source>Syncing Key List...</source>
        <translation type="vanished">正在同步金鑰列表...</translation>
    </message>
    <message>
        <source>Sync [%1/%2] %3 %4</source>
        <translation type="vanished">同步 [%1/%2] %3 %4</translation>
    </message>
    <message>
        <source>Key List Sync Done.</source>
        <translation type="vanished">金鑰列表同步完成。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="1836"/>
        <source>No key matches &quot;%1&quot;</source>
        <translation>沒有金鑰符合 &quot;%1&quot;</translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="1837"/>
        <source>%n key(s) match &quot;%1&quot;</source>
        <translation>
            <numerusform>有%n個金鑰與&quot;%1&quot;相符</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="86"/>
        <source>Default: used when an operation does not explicitly select a key database.</source>
        <translation>預設：當操作未明確指定金鑰資料庫時使用。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="108"/>
        <source>ID %1</source>
        <translation>ID %1</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::KeyMgmt</name>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="87"/>
        <source>All</source>
        <translation>全部</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="92"/>
        <source>Key Group</source>
        <translation>金鑰群組</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="98"/>
        <source>Only Public Key</source>
        <translation>僅公開金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="106"/>
        <source>Has Private Key</source>
        <translation>擁有私密金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="114"/>
        <source>Expiring Soon</source>
        <translation>即將過期</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="120"/>
        <source>No Primary Key</source>
        <translation>無主金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="130"/>
        <source>Revoked</source>
        <translation>已撤銷</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="137"/>
        <source>Expired</source>
        <translation>已過期</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="144"/>
        <source>Disabled</source>
        <translation>已停用</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="193"/>
        <source>KeyPair Management</source>
        <translation>金鑰對管理</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="250"/>
        <source>Copy</source>
        <translation>複製</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="260"/>
        <source>Export</source>
        <translation>匯出</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="268"/>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="727"/>
        <source>Key Operations</source>
        <translation>金鑰操作</translation>
    </message>
    <message>
        <source>Keyserver</source>
        <translation type="vanished">金鑰伺服器</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="277"/>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1411"/>
        <source>Category</source>
        <translation>類別</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="333"/>
        <source>Open</source>
        <translation>開啟</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="333"/>
        <source>Open Key File</source>
        <translation>開啟金鑰檔案</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="339"/>
        <source>Close</source>
        <translation>關閉</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="344"/>
        <source>New Keypair</source>
        <translation>新金鑰對</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="345"/>
        <source>Generate KeyPair</source>
        <translation>產生金鑰對</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="352"/>
        <source>Quick Generate</source>
        <translation>快速產生</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="353"/>
        <source>Generate a key pair in one click, with the default profile and user ID pattern from Settings</source>
        <translation>一鍵產生金鑰對，使用設定中的預設設定檔與使用者 ID 模式</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="362"/>
        <source>New Subkey</source>
        <translation>新子金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="363"/>
        <source>Generate Subkey For Selected KeyPair</source>
        <translation>為選定的金鑰對產生子金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="372"/>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="611"/>
        <source>File</source>
        <translation>檔案</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="373"/>
        <source>Import New Key From File</source>
        <translation>從檔案匯入新金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="379"/>
        <source>Clipboard</source>
        <translation>剪貼簿</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="380"/>
        <source>Import New Key From Clipboard</source>
        <translation>從剪貼簿匯入新金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="388"/>
        <source>Key Package</source>
        <translation>金鑰套件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="389"/>
        <source>Import Key(s) From a Key Package</source>
        <translation>從金鑰套件匯入金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="394"/>
        <source>Export To Clipboard</source>
        <translation>匯出至剪貼簿</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="395"/>
        <source>Export Checked Key(s) To Clipboard</source>
        <translation>將勾選的金鑰匯出至剪貼簿</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="400"/>
        <source>Export As Key Package</source>
        <translation>匯出為金鑰套件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="401"/>
        <source>Export Checked Key(s) To a Key Package</source>
        <translation>將勾選的金鑰匯出至金鑰套件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="406"/>
        <source>Export As OpenSSH</source>
        <translation>匯出為 OpenSSH</translation>
    </message>
    <message>
        <source>Export Checked Key As OpenSSH Format to File</source>
        <translation type="vanished">將勾選的金鑰以 OpenSSH 格式匯出至檔案</translation>
    </message>
    <message>
        <source>Delete Selected Key(s)</source>
        <translation type="vanished">刪除選取的金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="416"/>
        <source>Delete the Selected keys</source>
        <translation>刪除選取的金鑰</translation>
    </message>
    <message>
        <source>Delete Checked Key(s)</source>
        <translation type="vanished">刪除勾選的金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="407"/>
        <source>Export a single key in OpenSSH format to a file</source>
        <translation>將單一金鑰以 OpenSSH 格式匯出至檔案</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="415"/>
        <source>Delete Selected Keys</source>
        <translation>刪除選取的金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="422"/>
        <source>Refresh Key List</source>
        <translation>重新整理金鑰清單</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="423"/>
        <source>Re-read the keyring from disk</source>
        <translation>從磁碟重新讀取金鑰環</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="431"/>
        <source>Find Key</source>
        <translation>尋找金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="431"/>
        <source>Jump to the search box</source>
        <translation>跳至搜尋框</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="438"/>
        <source>Delete Checked Keys</source>
        <translation>刪除已勾選的金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="439"/>
        <source>Delete the Checked keys</source>
        <translation>刪除勾選的金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="444"/>
        <source>Show Key Details</source>
        <translation>顯示金鑰詳情</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="445"/>
        <source>Show Details for this Key</source>
        <translation>顯示此金鑰的詳情</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="450"/>
        <source>Set Owner Trust Level</source>
        <translation>設定擁有者信任等級</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="451"/>
        <source>Set how much you trust this key to certify others</source>
        <translation>設定您信任此金鑰認證他人的程度</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="492"/>
        <source>Copy Fingerprint</source>
        <translation>複製指紋</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="493"/>
        <source>Copy this key&apos;s full fingerprint to the clipboard</source>
        <translation>將此金鑰的完整指紋複製到剪貼簿</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="497"/>
        <source>Fingerprint</source>
        <translation>指紋</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="500"/>
        <source>Copy Key ID</source>
        <translation>複製金鑰 ID</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="501"/>
        <source>Copy this key&apos;s ID to the clipboard</source>
        <translation>將此金鑰的 ID 複製到剪貼簿</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="505"/>
        <source>Key ID</source>
        <translation>金鑰 ID</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="509"/>
        <source>Copy Email</source>
        <translation>複製電子郵件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="510"/>
        <source>Copy this key&apos;s email address to the clipboard</source>
        <translation>將此金鑰的電子郵件地址複製到剪貼簿</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="514"/>
        <source>Email</source>
        <translation>電子郵件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="518"/>
        <source>Copy Public Key Block</source>
        <translation>複製公鑰區塊</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="519"/>
        <source>Copy this key&apos;s armored public key block to the clipboard, ready to paste or send</source>
        <translation>將此金鑰的 ASCII 裝甲公鑰區塊複製到剪貼簿，以便貼上或傳送</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="529"/>
        <source>Certify Key...</source>
        <translation>認證金鑰...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="530"/>
        <source>Sign this key&apos;s identity with your key</source>
        <translation>使用您的金鑰簽署此金鑰的身份</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="541"/>
        <source>Set Expiry...</source>
        <translation>設定到期日...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="541"/>
        <source>Change when this key expires</source>
        <translation>變更此金鑰的到期日</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="553"/>
        <source>Export Public Key...</source>
        <translation>匯出公鑰...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="554"/>
        <source>Save this key&apos;s public half to a file you can send</source>
        <translation>將此金鑰的公鑰部分儲存到可傳送的檔案</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="563"/>
        <source>Export Private Key...</source>
        <translation>匯出私鑰...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="564"/>
        <source>Save this key&apos;s private half to a file — keep it to yourself</source>
        <translation>將此金鑰的私鑰部分儲存到檔案 — 請自行妥善保管</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="573"/>
        <source>Generate Revocation Certificate...</source>
        <translation>產生吊銷證書...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="574"/>
        <source>Create a certificate that can revoke this key, to store somewhere safe in case you ever lose control of it</source>
        <translation>建立可用於吊銷此金鑰的憑證，並儲存在安全處，以備您失去金鑰控制權時使用</translation>
    </message>
    <message>
        <source>Search Keyserver...</source>
        <translation type="vanished">搜尋金鑰伺服器...</translation>
    </message>
    <message>
        <source>Search a keyserver and import keys</source>
        <translation type="vanished">搜尋金鑰伺服器並匯入金鑰</translation>
    </message>
    <message>
        <source>Publish Key to Keyserver...</source>
        <translation type="vanished">發佈金鑰至金鑰伺服器...</translation>
    </message>
    <message>
        <source>Refresh Selected from Keyserver</source>
        <translation type="vanished">從金鑰伺服器重新整理選取項目</translation>
    </message>
    <message>
        <source>Fetch the latest copy of these key(s) from the key server, picking up new signatures and revocations</source>
        <translation type="vanished">從金鑰伺服器擷取這些金鑰的最新副本，以取得新的簽章與吊銷資訊</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="586"/>
        <source>Set Owner Trust for Checked Keys...</source>
        <translation>設定勾選金鑰的擁有者信任...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="587"/>
        <source>Give every checked key the same owner trust level</source>
        <translation>為每個已勾選的金鑰設定相同的擁有者信任層級</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="592"/>
        <source>Extend Expiry of Checked Keys...</source>
        <translation>延長勾選金鑰的到期日...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="593"/>
        <source>Push back the expiry date of every checked private key in one step</source>
        <translation>一次性延後所有已勾選私鑰的到期日</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="599"/>
        <source>Back Up All Private Keys...</source>
        <translation>備份所有私鑰...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="600"/>
        <source>Export every private key in this keyring to a single key package</source>
        <translation>將此金鑰環中的所有私鑰匯出至單一金鑰套件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="615"/>
        <source>Edit</source>
        <translation>編輯</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="624"/>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="683"/>
        <source>Key</source>
        <translation>金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="625"/>
        <source>Generate Key</source>
        <translation>產生金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="630"/>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="706"/>
        <source>Import Key</source>
        <translation>匯入金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="637"/>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="713"/>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="714"/>
        <source>Export Key</source>
        <translation>匯出金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="653"/>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="740"/>
        <source>Delete</source>
        <translation>刪除</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="658"/>
        <source>Operations</source>
        <translation>操作</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="669"/>
        <source>Bulk</source>
        <translation>批次</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="707"/>
        <source>Import key</source>
        <translation>匯入金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="728"/>
        <source>Certify, set expiry, add a subkey, set trust, revoke</source>
        <translation>認證、設定到期日、新增子金鑰、設定信任、吊銷</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="741"/>
        <source>Delete the selected or the checked keys</source>
        <translation>刪除已選取或已勾選的金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="747"/>
        <source>View</source>
        <translation>檢視</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="861"/>
        <source>Deleting Keys</source>
        <translation>正在刪除金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="862"/>
        <source>Are you sure that you want to delete the following keys?</source>
        <translation>您確定要刪除下列金鑰嗎？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="864"/>
        <source>The action can not be undone.</source>
        <translation>此操作無法復原。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="921"/>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="933"/>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1139"/>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1150"/>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1163"/>
        <source>Error</source>
        <translation>錯誤</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="950"/>
        <source>%1 is empty</source>
        <translation>%1 為空</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="954"/>
        <source>%1 copied to clipboard</source>
        <translation>%1 已複製到剪貼簿</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1009"/>
        <source>Nothing to Extend</source>
        <translation>無可延長</translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1010"/>
        <source>None of the %n selected key(s) has a private key, so their expiry cannot be changed. Expiry is set on keys you own.</source>
        <translation>
            <numerusform>在所選的 %n 個金鑰中，沒有任何一個擁有私鑰，因此無法更改其過期時間。過期時間僅能設定於您擁有的金鑰上。</numerusform>
        </translation>
    </message>
    <message>
        <source>Please check or select a key before doing this operation.</source>
        <translation type="vanished">請先勾選或選取金鑰再執行此操作。</translation>
    </message>
    <message>
        <source>Publish Key to Keyserver</source>
        <translation type="vanished">將金鑰發布至金鑰伺服器</translation>
    </message>
    <message>
        <source>You are about to upload the following public key(s) to the default keyserver:</source>
        <translation type="vanished">您即將將下列公鑰上傳至預設金鑰伺服器：</translation>
    </message>
    <message>
        <source>Publication is &lt;b&gt;permanent and public&lt;/b&gt;: the key(s) cannot be removed from most keyservers once uploaded. Only the public part is uploaded, never your private key.</source>
        <translation type="vanished">發布是&lt;b&gt;永久且公開的&lt;/b&gt;：金鑰一旦上傳，便無法從大多數金鑰伺服器中移除。僅上傳公開部分，絕不會上傳您的私鑰。</translation>
    </message>
    <message>
        <source>Do you want to proceed?</source>
        <translation type="vanished">是否要繼續？</translation>
    </message>
    <message>
        <source>Upload Failed</source>
        <translation type="vanished">上傳失敗</translation>
    </message>
    <message>
        <source>The public key was uploaded to the key server.</source>
        <translation type="vanished">公鑰已上傳至金鑰伺服器。</translation>
    </message>
    <message>
        <source>The public key was uploaded to %1.</source>
        <translation type="vanished">公鑰已上傳至 %1。</translation>
    </message>
    <message>
        <source>Fingerprint: %1</source>
        <translation type="vanished">指紋：%1</translation>
    </message>
    <message>
        <source>Upload Complete</source>
        <translation type="vanished">上傳完成</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="962"/>
        <source>Undefined</source>
        <translation>未定義</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="962"/>
        <source>Never</source>
        <translation>從未</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="962"/>
        <source>Marginal</source>
        <translation>邊際</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="962"/>
        <source>Full</source>
        <translation>完整</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="963"/>
        <source>Ultimate</source>
        <translation>終極</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="967"/>
        <source>Modify Owner Trust Level</source>
        <translation>修改擁有者信任層級</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="968"/>
        <source>Trust level to apply to %1 checked key(s):</source>
        <translation>要套用到 %1 個已勾選金鑰的信任層級：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="987"/>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1062"/>
        <source>Partially Failed</source>
        <translation>部分失敗</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="988"/>
        <source>Failed to set owner trust on %1 key(s).</source>
        <translation>無法設定 %1 個金鑰的擁有者信任。</translation>
    </message>
    <message>
        <source>Please check some private keys before doing this operation.</source>
        <translation type="vanished">請先勾選一些私鑰再執行此操作。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1017"/>
        <source>Extend Expiry of Checked Keys</source>
        <translation>延長已勾選金鑰的有效期限</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1020"/>
        <source>New expiry date to apply to %1 private key(s):</source>
        <translation>要套用到 %1 個私鑰的新到期日：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1028"/>
        <source>Never expires</source>
        <translation>永不過期</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1047"/>
        <source>Extending Expiry</source>
        <translation>正在延長有效期限</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1063"/>
        <source>Failed to update expiry on %1 key(s).</source>
        <translation>無法更新 %1 個金鑰的有效期限。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1081"/>
        <source>No Private Keys</source>
        <translation>無私鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1082"/>
        <source>There are no private keys in this keyring to back up.</source>
        <translation>此金鑰環中沒有可備份的私鑰。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1095"/>
        <source>private key(s) backed up</source>
        <translation>私鑰已備份</translation>
    </message>
    <message>
        <source>Enter PIN</source>
        <translation type="vanished">輸入 PIN 碼</translation>
    </message>
    <message>
        <source>Please enter PIN to decrypt the Key:</source>
        <translation type="vanished">請輸入 PIN 碼以解密金鑰：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1410"/>
        <source>Category (%1 keys)</source>
        <translation>分類（%1 個金鑰）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1422"/>
        <source>Remove From This Category</source>
        <translation>從此分類移除</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1458"/>
        <source>New Category...</source>
        <translation>新增分類...</translation>
    </message>
    <message>
        <source>New Category</source>
        <translation type="vanished">新增分類</translation>
    </message>
    <message>
        <source>Category name:</source>
        <translation type="vanished">分類名稱：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1489"/>
        <source>%1 keys · %2 private · %3 expiring soon · %4 expired or revoked</source>
        <translation>%1 個金鑰 · %2 個私鑰 · %3 個即將到期 · %4 個已過期或已吊銷</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1496"/>
        <source>%1 key(s) expire within %2 days. See the &quot;Expiring Soon&quot; tab.</source>
        <translation>%1 個金鑰將在 %2 天內到期。請參閱「即將到期」標籤。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1500"/>
        <source>No key expires within the next %1 days.</source>
        <translation>在未來 %1 天內沒有金鑰到期。</translation>
    </message>
    <message>
        <source>Forbidden</source>
        <translation type="vanished">禁止操作</translation>
    </message>
    <message>
        <source>Upload the checked public key(s) to the key server configured as the default</source>
        <translation type="vanished">將已勾選的公鑰上傳至設為預設的金鑰伺服器</translation>
    </message>
    <message>
        <source>Please check some keys before doing this operation.</source>
        <translation type="vanished">執行此操作前，請先勾選金鑰。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="895"/>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1178"/>
        <source>key(s) exported</source>
        <translation>金鑰已匯出</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="911"/>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1129"/>
        <source>Exporting</source>
        <translation>正在匯出</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="922"/>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="934"/>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1140"/>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1151"/>
        <source>Unknown error occurred</source>
        <translation>發生未知錯誤</translation>
    </message>
    <message>
        <source>The public key was uploaded to the key server.

Fingerprint: %1</source>
        <translation type="vanished">公鑰已上傳至金鑰伺服器。

指紋：%1</translation>
    </message>
    <message>
        <source>The public key was uploaded to %1.

Fingerprint: %2</source>
        <translation type="vanished">公鑰已上傳至 %1。

指紋：%2</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1110"/>
        <source>Invalid Operation</source>
        <translation>無效的操作</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1111"/>
        <source>If a key pair does not have a private key then it will not be able to generate sub-keys.</source>
        <translation>若金鑰對不包含私密金鑰，則無法產生子金鑰。</translation>
    </message>
    <message>
        <source>Please check a key before performing this operation.</source>
        <translation type="vanished">執行此操作前，請先勾選金鑰。</translation>
    </message>
    <message>
        <source>This operation accepts just a single key.</source>
        <translation type="vanished">此操作僅接受單一金鑰。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1164"/>
        <source>This key may not be able to export as OpenSSH format. Please check the key-size of the subkey(s) used to sign.</source>
        <translation>此金鑰可能無法匯出為 OpenSSH 格式。請檢查用於簽章的子金鑰之金鑰長度。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1173"/>
        <source>Export OpenSSH Key To File</source>
        <translation>將 OpenSSH 金鑰匯出至檔案</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1174"/>
        <source>OpenSSH Public Key Files</source>
        <translation>OpenSSH 公開金鑰檔案</translation>
    </message>
    <message>
        <source>Import Key Package</source>
        <translation type="vanished">匯入金鑰套件</translation>
    </message>
    <message>
        <source>Cannot open this file. Please make sure that this is a regular file and it&apos;s readable.</source>
        <translation type="vanished">無法開啟此檔案。請確認這是一個一般檔案且可讀取。</translation>
    </message>
    <message>
        <source>The target file is too large for a key package.</source>
        <translation type="vanished">目標檔案對於金鑰套件而言過大。</translation>
    </message>
    <message>
        <source>Import Key Package Passphrase File</source>
        <translation type="vanished">匯入金鑰套件通行片語檔案</translation>
    </message>
    <message>
        <source>Key Package Passphrase File</source>
        <translation type="vanished">金鑰套件通行片語檔案</translation>
    </message>
    <message>
        <source>The target file is too large for a key package passphrase.</source>
        <translation type="vanished">目標檔案對於金鑰套件通行片語而言過大。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1196"/>
        <source>key(s) imported</source>
        <translation>已匯入金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1003"/>
        <source>Not every selected key could be deleted. The key list shows the ones that are still there.</source>
        <translation>並非所有已選取的金鑰都能刪除。金鑰清單會顯示仍然存在的金鑰。</translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1156"/>
        <source>New expiry date to apply to %n private key(s):</source>
        <translation>
            <numerusform>要套用到 %n 個私鑰的新到期日：</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1200"/>
        <source>Failed to update expiry on %n key(s).</source>
        <translation>
            <numerusform>無法更新 %n 個金鑰的有效期限。</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1315"/>
        <source>All Files</source>
        <translation>所有檔案</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1322"/>
        <source>Export Error</source>
        <translation>匯出錯誤</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1323"/>
        <source>Couldn&apos;t open %1 for writing</source>
        <translation>無法開啟 %1 進行寫入</translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1545"/>
        <source>Category (%n keys)</source>
        <translation>
            <numerusform>分類（%n 個金鑰）</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1649"/>
        <source>%n key(s) expire within %1 days. See the &quot;Expiring Soon&quot; tab.</source>
        <translation>
            <numerusform>%n 個金鑰將在 %1 天內到期。請參閱「即將到期」標籤。</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1103"/>
        <source>Trust level to apply to %n checked key(s):</source>
        <translation>
            <numerusform>要套用到 %n 個已勾選金鑰的信任層級：</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1123"/>
        <source>Failed to set owner trust on %n key(s).</source>
        <translation>
            <numerusform>無法設定 %n 個金鑰的擁有者信任。</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1115"/>
        <source>Modifying Owner Trust</source>
        <translation>正在修改擁有者信任</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::KeyNewUIDDialog</name>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyNewUIDDialog.cpp" line="52"/>
        <source>Add a new User ID</source>
        <translation>新增一個使用者 ID</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyNewUIDDialog.cpp" line="59"/>
        <source>A User ID pairs a name with an optional email and comment. The name is required.</source>
        <translation>使用者 ID 將名稱與可選的電子郵件和註解配對。名稱為必填項。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyNewUIDDialog.cpp" line="65"/>
        <source>Full name</source>
        <translation>全名</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyNewUIDDialog.cpp" line="68"/>
        <source>name@example.com</source>
        <translation>name@example.com</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyNewUIDDialog.cpp" line="71"/>
        <source>Optional comment</source>
        <translation>可選註解</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyNewUIDDialog.cpp" line="77"/>
        <source>Name</source>
        <translation>姓名</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyNewUIDDialog.cpp" line="78"/>
        <source>Email</source>
        <translation>電子郵件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyNewUIDDialog.cpp" line="79"/>
        <source>Comment</source>
        <translation>註解</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyNewUIDDialog.cpp" line="86"/>
        <source>Create</source>
        <translation>建立</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyNewUIDDialog.cpp" line="97"/>
        <source>The new User ID will be set as the primary User ID.</source>
        <translation>新的使用者 ID 將被設為主要使用者 ID。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyNewUIDDialog.cpp" line="146"/>
        <source>Enter a name for the User ID.</source>
        <translation>請輸入使用者 ID 的名稱。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyNewUIDDialog.cpp" line="159"/>
        <source>Please give a valid email address.</source>
        <translation>請提供有效的電子郵件地址。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyNewUIDDialog.cpp" line="161"/>
        <source>Ready to create the User ID.</source>
        <translation>已準備好建立使用者 ID。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyNewUIDDialog.cpp" line="203"/>
        <source>Successful Operation</source>
        <translation>操作成功</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyNewUIDDialog.cpp" line="204"/>
        <source>Successfully added a new UID.</source>
        <translation>成功新增一個新的 UID。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyNewUIDDialog.cpp" line="212"/>
        <source>Operation Failed</source>
        <translation>操作失敗</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyNewUIDDialog.cpp" line="213"/>
        <source>An error occurred during the operation.</source>
        <translation>操作期間發生錯誤。</translation>
    </message>
    <message>
        <source>Notice: The New UID Created will be set as Primary.</source>
        <translation type="vanished">注意：新建立的使用者 ID 將被設為主要 ID。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyNewUIDDialog.cpp" line="123"/>
        <source>Create New UID</source>
        <translation>建立新使用者 ID</translation>
    </message>
    <message>
        <source>Name must contain at least five characters.</source>
        <translation type="vanished">姓名必須至少包含五個字元。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyNewUIDDialog.cpp" line="153"/>
        <source>Name and comment must not contain the characters &apos;(&apos;, &apos;)&apos;, &apos;&lt;&apos;, &apos;&gt;&apos; or control characters.</source>
        <translation>姓名與註解不得包含字元 &apos;(&apos;, &apos;)&apos;, &apos;&lt;&apos;, &apos;&gt;&apos; 或控制字元。</translation>
    </message>
    <message>
        <source>Please give a email address.</source>
        <translation type="vanished">請提供電子郵件地址。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyNewUIDDialog.cpp" line="217"/>
        <source>Creating UID</source>
        <translation>正在建立 UID</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::KeyPairDetailTab</name>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairDetailTab.cpp" line="74"/>
        <source>Owner</source>
        <translation>擁有者</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairDetailTab.cpp" line="75"/>
        <source>Primary Key</source>
        <translation>主金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairDetailTab.cpp" line="76"/>
        <source>Fingerprint</source>
        <translation>指紋</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairDetailTab.cpp" line="77"/>
        <source>Additional UIDs</source>
        <translation>額外使用者 ID</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairDetailTab.cpp" line="116"/>
        <source>Name</source>
        <translation>姓名</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairDetailTab.cpp" line="117"/>
        <source>Email Address</source>
        <translation>電子郵件地址</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairDetailTab.cpp" line="118"/>
        <source>Comment</source>
        <translation>註解</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairDetailTab.cpp" line="131"/>
        <source>Key ID</source>
        <translation>金鑰 ID</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairDetailTab.cpp" line="135"/>
        <source>Algorithm</source>
        <translation>演算法</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairDetailTab.cpp" line="139"/>
        <source>Algorithm Detail</source>
        <translation>演算法詳情</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairDetailTab.cpp" line="144"/>
        <source>Key Format Version</source>
        <translation>金鑰格式版本</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairDetailTab.cpp" line="152"/>
        <source>Key Size</source>
        <translation>金鑰長度</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairDetailTab.cpp" line="156"/>
        <source>Usage</source>
        <translation>用途</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairDetailTab.cpp" line="161"/>
        <source>Owner Trust Level</source>
        <translation>擁有者信任等級</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairDetailTab.cpp" line="169"/>
        <source>Create Date (Local Time)</source>
        <translation>建立日期（本地時間）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairDetailTab.cpp" line="175"/>
        <source>Expires on (Local Time)</source>
        <translation>過期日期（本地時間）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairDetailTab.cpp" line="183"/>
        <source>Last Update (Local Time)</source>
        <translation>最後更新（本地時間）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairDetailTab.cpp" line="188"/>
        <source>Primary Key Existence</source>
        <translation>主金鑰存在狀態</translation>
    </message>
    <message>
        <source>Notice: The public key has been published on the key server.</source>
        <translation type="vanished">注意：公鑰已發佈於金鑰伺服器。</translation>
    </message>
    <message>
        <source>Notice: The public key has been published on %1.</source>
        <translation type="vanished">注意：公鑰已發佈於 %1。</translation>
    </message>
    <message>
        <source>Copy</source>
        <translation type="vanished">複製</translation>
    </message>
    <message>
        <source>copy fingerprint to clipboard</source>
        <translation type="vanished">將指紋複製到剪貼簿</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairDetailTab.cpp" line="245"/>
        <source>Exists</source>
        <translation>存在</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairDetailTab.cpp" line="245"/>
        <source>Not Exists</source>
        <translation>不存在</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairDetailTab.cpp" line="268"/>
        <source>Certificate</source>
        <translation>憑證</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairDetailTab.cpp" line="270"/>
        <source>Encrypt</source>
        <translation>加密</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairDetailTab.cpp" line="271"/>
        <source>Sign</source>
        <translation>簽章</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairDetailTab.cpp" line="272"/>
        <source>Auth</source>
        <translation>驗證</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairDetailTab.cpp" line="298"/>
        <source>Never Expire</source>
        <translation>永不過期</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairDetailTab.cpp" line="317"/>
        <source>No Data</source>
        <translation>無資料</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairDetailTab.cpp" line="332"/>
        <source>Warning: The primary key has expired.</source>
        <translation>警告：主金鑰已過期。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairDetailTab.cpp" line="335"/>
        <source>Warning: The primary key has been revoked.</source>
        <translation>警告：主金鑰已被撤銷。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairDetailTab.cpp" line="338"/>
        <source>Warning: The primary key is not exists.</source>
        <translation>警告：主金鑰不存在。</translation>
    </message>
    <message>
        <source>Notice: The public key has been published on keys.openpgp.org.</source>
        <translation type="vanished">注意：公開金鑰已發佈至 keys.openpgp.org。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairDetailTab.cpp" line="338"/>
        <source>This key has been revoked and must not be used any more.</source>
        <translation>此金鑰已被吊銷，不得再使用。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairDetailTab.cpp" line="342"/>
        <source>This key has expired.</source>
        <translation>此金鑰已過期。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairDetailTab.cpp" line="347"/>
        <source>The primary key&apos;s secret is not on this device. The subkeys can still sign and decrypt, but this key cannot certify or be changed.</source>
        <translation>主金鑰的私鑰不在此裝置上。子金鑰仍可簽署與解密，但此金鑰無法進行認證或變更。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::KeyPairOperaTab</name>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairOperaTab.cpp" line="73"/>
        <source>General Operations</source>
        <translation>一般操作</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairOperaTab.cpp" line="79"/>
        <source>Export Public Key</source>
        <translation>匯出公開金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairOperaTab.cpp" line="87"/>
        <source>Export Private Key</source>
        <translation>匯出私密金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairOperaTab.cpp" line="98"/>
        <source>Modify Expiration Datetime (Primary Key)</source>
        <translation>修改到期日（主金鑰）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairOperaTab.cpp" line="105"/>
        <source>Modify Password</source>
        <translation>修改密碼</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairOperaTab.cpp" line="177"/>
        <source>Generate Revoke Certificate</source>
        <translation>產生撤銷憑證</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairOperaTab.cpp" line="114"/>
        <source>Revoke Certificate Operation</source>
        <translation>撤銷憑證操作</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairOperaTab.cpp" line="125"/>
        <source>Set Owner Trust Level</source>
        <translation>設定擁有者信任等級</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairOperaTab.cpp" line="161"/>
        <source>Export Full Secret Key</source>
        <translation>匯出完整秘密金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairOperaTab.cpp" line="169"/>
        <source>Export Shortest Secret Key</source>
        <translation>匯出精簡秘密金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairOperaTab.cpp" line="182"/>
        <source>Import Revoke Certificate</source>
        <translation>匯入撤銷憑證</translation>
    </message>
    <message>
        <source>Export Key To File</source>
        <translation type="vanished">將金鑰匯出至檔案</translation>
    </message>
    <message>
        <source>Key Files</source>
        <translation type="vanished">金鑰檔案</translation>
    </message>
    <message>
        <source>Export Error</source>
        <translation type="vanished">匯出錯誤</translation>
    </message>
    <message>
        <source>Couldn&apos;t open %1 for writing</source>
        <translation type="vanished">無法開啟 %1 以進行寫入</translation>
    </message>
    <message>
        <source>Export Successful</source>
        <translation type="vanished">匯出成功</translation>
    </message>
    <message>
        <source>The key has been successfully exported to %1.</source>
        <translation type="vanished">金鑰已成功匯出至 %1。</translation>
    </message>
    <message>
        <source>WARNING: You are about to export your</source>
        <translation type="vanished">警告：您即將匯出您的</translation>
    </message>
    <message>
        <source>PRIVATE KEY</source>
        <translation type="vanished">私密金鑰</translation>
    </message>
    <message>
        <source>This is NOT your Public Key, so &lt;b&gt;DO NOT&lt;/b&gt; share it with anyone.</source>
        <translation type="vanished">這&lt;b&gt;不是&lt;/b&gt;您的公開金鑰，因此&lt;b&gt;請勿&lt;/b&gt;與任何人分享。</translation>
    </message>
    <message>
        <source>You are exporting a &lt;b&gt;minimum size&lt;/b&gt; private key, which removes all signatures except for the latest self-signatures.</source>
        <translation type="vanished">您正在匯出&lt;b&gt;精簡版&lt;/b&gt;私密金鑰，這將移除除最新自我簽章以外的所有簽章。</translation>
    </message>
    <message>
        <source>Do you &lt;b&gt;REALLY&lt;/b&gt; want to proceed?</source>
        <translation type="vanished">您&lt;b&gt;真的&lt;/b&gt;要繼續嗎？</translation>
    </message>
    <message>
        <source>Exporting Short Private Key</source>
        <translation type="vanished">正在匯出精簡私密金鑰</translation>
    </message>
    <message>
        <source>This operation will export your &lt;b&gt;private key&lt;/b&gt;, including both the main key and all subkeys, into an external file. This key is extremely sensitive, and anyone with access to it can impersonate you. DO NOT share this file with anyone!</source>
        <translation type="vanished">此操作會將您的&lt;b&gt;私密金鑰&lt;/b&gt;（包含主金鑰及所有子金鑰）匯出至外部檔案。此金鑰極度敏感，任何取得此檔案的人皆可冒充您的身分。請勿與任何人分享此檔案！</translation>
    </message>
    <message>
        <source>Are you &lt;b&gt;ABSOLUTELY SURE&lt;/b&gt; you want to proceed?</source>
        <translation type="vanished">您&lt;b&gt;絕對確定&lt;/b&gt;要繼續嗎？</translation>
    </message>
    <message>
        <source>Exporting Private Key</source>
        <translation type="vanished">正在匯出私密金鑰</translation>
    </message>
    <message>
        <source>Unknown Error</source>
        <translation type="vanished">未知錯誤</translation>
    </message>
    <message>
        <source>Caught unknown error while exporting the key.</source>
        <translation type="vanished">匯出金鑰時發生未知錯誤。</translation>
    </message>
    <message>
        <source>0 -&gt; No Reason.</source>
        <translation type="vanished">0 -&gt; 無原因。</translation>
    </message>
    <message>
        <source>1 -&gt; This key is no more safe.</source>
        <translation type="vanished">1 -&gt; 此金鑰不再安全。</translation>
    </message>
    <message>
        <source>2 -&gt; Key is outdated.</source>
        <translation type="vanished">2 -&gt; 金鑰已過期。</translation>
    </message>
    <message>
        <source>3 -&gt; Key is no longer used</source>
        <translation type="vanished">3 -&gt; 金鑰已不再使用</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairOperaTab.cpp" line="247"/>
        <source>Revocation Certificates</source>
        <translation>撤銷憑證</translation>
    </message>
    <message>
        <source>Generate revocation certificate</source>
        <translation type="vanished">產生撤銷憑證</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairOperaTab.cpp" line="234"/>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairOperaTab.cpp" line="246"/>
        <source>Import Key Revocation Certificate</source>
        <translation>匯入金鑰撤銷憑證</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairOperaTab.cpp" line="235"/>
        <source>You are about to import the</source>
        <translation>您即將匯入</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairOperaTab.cpp" line="236"/>
        <source>REVOCATION CERTIFICATE</source>
        <translation>撤銷憑證</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairOperaTab.cpp" line="237"/>
        <source>A successful import will result in the key being irreversibly revoked.</source>
        <translation>匯入成功將導致該金鑰被永久撤銷。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairOperaTab.cpp" line="239"/>
        <source>Do you REALLY want to execute this operation?</source>
        <translation>您真的要執行此操作嗎？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairOperaTab.cpp" line="255"/>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairOperaTab.cpp" line="264"/>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairOperaTab.cpp" line="272"/>
        <source>Error</source>
        <translation>錯誤</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairOperaTab.cpp" line="256"/>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairOperaTab.cpp" line="273"/>
        <source>Cannot open this file. Please make sure that this is a regular file and it&apos;s readable.</source>
        <translation>無法開啟此檔案。請確保這是一個一般檔案且可讀取。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairOperaTab.cpp" line="265"/>
        <source>The target file is too large for a key revocation certificate.</source>
        <translation>目標檔案對於金鑰撤銷憑證而言過大。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairOperaTab.cpp" line="295"/>
        <source>This file is not a key revocation certificate.</source>
        <translation>此檔案不是金鑰撤銷憑證。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairOperaTab.cpp" line="296"/>
        <source>This certificate revokes a different key (%1), not the one shown here.</source>
        <translation>此憑證撤銷的是另一把金鑰（%1），不是這裡顯示的金鑰。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairOperaTab.cpp" line="308"/>
        <source>The revocation certificate could not be imported, so the key has not been revoked.</source>
        <translation>無法匯入撤銷憑證，因此該金鑰尚未被撤銷。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairOperaTab.cpp" line="315"/>
        <source>Key Revoked</source>
        <translation>金鑰已撤銷</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairOperaTab.cpp" line="316"/>
        <source>The key has been revoked.</source>
        <translation>該金鑰已被撤銷。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::KeyPairPhotosTab</name>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairPhotosTab.cpp" line="56"/>
        <source>Type</source>
        <translation>類型</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairPhotosTab.cpp" line="56"/>
        <source>Flags</source>
        <translation>旗標</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairPhotosTab.cpp" line="56"/>
        <source>Date</source>
        <translation>日期</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairPhotosTab.cpp" line="56"/>
        <source>Size</source>
        <translation>大小</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairPhotosTab.cpp" line="56"/>
        <source>Thumbnail</source>
        <translation>縮圖</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairPhotosTab.cpp" line="106"/>
        <source>List of Photo IDs (%1)</source>
        <translation>相片 ID 列表 (%1)</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairPhotosTab.cpp" line="107"/>
        <source>Photo Viewer</source>
        <translation>相片檢視器</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::KeyPairSubkeyTab</name>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="181"/>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="310"/>
        <source>Key ID</source>
        <translation>金鑰 ID</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="191"/>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="310"/>
        <source>Algorithm</source>
        <translation>演算法</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="196"/>
        <source>Algorithm Detail</source>
        <translation>演算法詳情</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="202"/>
        <source>Key Size</source>
        <translation>金鑰長度</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="207"/>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="310"/>
        <source>Usage</source>
        <translation>用途</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="212"/>
        <source>Expires On (Local Time)</source>
        <translation>過期時間（本地時間）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="219"/>
        <source>Create Date (Local Time)</source>
        <translation>建立日期（本地時間）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="223"/>
        <source>Existence</source>
        <translation>存在狀態</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="234"/>
        <source>Key in Smart Card</source>
        <translation>智慧卡中的金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="239"/>
        <source>Fingerprint</source>
        <translation>指紋</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="98"/>
        <source>List of the primary key and subkey(s)</source>
        <translation>主金鑰與子金鑰列表</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="99"/>
        <source>Detail of Selected Primary Key/Subkey</source>
        <translation>所選主金鑰/子金鑰詳情</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="103"/>
        <source>New Subkey</source>
        <translation>新增子金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="106"/>
        <source>Add ADSK(s)</source>
        <translation>新增 ADSK</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="186"/>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="310"/>
        <source>Key Type</source>
        <translation>金鑰類型</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="229"/>
        <source>Revoked</source>
        <translation>已撤銷</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="125"/>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="138"/>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="493"/>
        <source>Export Subkey</source>
        <translation>匯出子金鑰</translation>
    </message>
    <message>
        <source>Create Date</source>
        <translation type="vanished">建立日期</translation>
    </message>
    <message>
        <source>Expire Date</source>
        <translation type="vanished">過期日期</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="331"/>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="498"/>
        <source>Primary Key</source>
        <translation>主金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="331"/>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="499"/>
        <source>Subkey</source>
        <translation>子金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="332"/>
        <source>ADSK</source>
        <translation>ADSK</translation>
    </message>
    <message>
        <source>Never Expire</source>
        <translation type="vanished">永不過期</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="472"/>
        <source>Never Expires</source>
        <translation>永不過期</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="434"/>
        <source>Exists</source>
        <translation>存在</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="131"/>
        <source>Exporting subkeys is not supported by the current OpenPGP backend.</source>
        <translation>目前的 OpenPGP 後端不支援匯出子金鑰。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="435"/>
        <source>Not Exists</source>
        <translation>不存在</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="438"/>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="501"/>
        <source>Yes</source>
        <translation>是</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="438"/>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="501"/>
        <source>No</source>
        <translation>否</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="138"/>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="492"/>
        <source>Export Primary Key</source>
        <translation>匯出主金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="511"/>
        <source>Edit Expire Date</source>
        <translation>編輯過期日期</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="515"/>
        <source>Export</source>
        <translation>匯出</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="519"/>
        <source>Delete</source>
        <translation>刪除</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="523"/>
        <source>Revoke</source>
        <translation>撤銷</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="527"/>
        <source>Change Passphrase</source>
        <translation>變更通關片語</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="531"/>
        <source>Move to Card</source>
        <translation>移至卡片</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="653"/>
        <source>Exporting Subkey</source>
        <translation>匯出子金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="654"/>
        <source>You are about to export a private subkey.</source>
        <translation>您即將匯出一個私有子金鑰。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="655"/>
        <source>While subkeys are less critical than the primary key, they should still be handled with care.</source>
        <translation>雖然子金鑰的重要性低於主金鑰，但仍應謹慎處理。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="658"/>
        <source>Do you want to proceed with exporting this subkey?</source>
        <translation>您確定要繼續匯出此子金鑰嗎？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="685"/>
        <source>Export Key To File</source>
        <translation>將金鑰匯出至檔案</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="686"/>
        <source>Key Files</source>
        <translation>金鑰檔案</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="691"/>
        <source>Export Error</source>
        <translation>匯出錯誤</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="692"/>
        <source>Couldn&apos;t open %1 for writing</source>
        <translation>無法開啟 %1 以進行寫入</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="702"/>
        <source>&lt;h3&gt;You are about to delete the subkey:&lt;/h3&gt;&lt;br /&gt;&lt;b&gt;KeyID:&lt;/b&gt; %1&lt;br /&gt;&lt;br /&gt;This action is irreversible. Please confirm.</source>
        <translation>&lt;h3&gt;您即將刪除以下子金鑰：&lt;/h3&gt;&lt;br /&gt;&lt;b&gt;金鑰 ID：&lt;/b&gt; %1&lt;br /&gt;&lt;br /&gt;此操作無法復原。請確認。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="708"/>
        <source>Delete Subkey Confirmation</source>
        <translation>刪除子金鑰確認</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="723"/>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="808"/>
        <source>Illegal Operation</source>
        <translation>非法操作</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="724"/>
        <source>Cannot delete the primary key or an invalid subkey.</source>
        <translation>無法刪除主金鑰或無效的子金鑰。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="732"/>
        <source>Operation Failed</source>
        <translation>操作失敗</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="733"/>
        <source>The selected subkey could not be deleted. Please check your permissions or try again.</source>
        <translation>無法刪除所選的子金鑰。請檢查您的權限或稍後再試。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="739"/>
        <source>Operation Successful</source>
        <translation>操作成功</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="740"/>
        <source>The subkey with KeyID %1 has been successfully deleted.</source>
        <translation>金鑰 ID 為 %1 的子金鑰已成功刪除。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="785"/>
        <source>&lt;h3&gt;Revoke Subkey Confirmation&lt;/h3&gt;&lt;br /&gt;&lt;b&gt;KeyID:&lt;/b&gt; %1&lt;br /&gt;&lt;br /&gt;Revoking a subkey will make it permanently unusable. This action is &lt;b&gt;irreversible&lt;/b&gt;.&lt;br /&gt;Are you sure you want to revoke this subkey?</source>
        <translation>&lt;h3&gt;撤銷子金鑰確認&lt;/h3&gt;&lt;br /&gt;&lt;b&gt;金鑰 ID：&lt;/b&gt; %1&lt;br /&gt;&lt;br /&gt;撤銷子金鑰將使其永久無法使用。此操作&lt;b&gt;無法復原&lt;/b&gt;。&lt;br /&gt;您確定要撤銷此子金鑰嗎？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="792"/>
        <source>Revoke Subkey</source>
        <translation>撤銷子金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="809"/>
        <source>Cannot revoke the primary key or an invalid subkey.</source>
        <translation>無法撤銷主金鑰或無效的子金鑰。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="814"/>
        <source>0 -&gt; No Reason.</source>
        <translation>0 -&gt; 無原因。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="814"/>
        <source>1 -&gt; This key is no more safe.</source>
        <translation>1 -&gt; 此金鑰不再安全。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="815"/>
        <source>2 -&gt; Key is outdated.</source>
        <translation>2 -&gt; 金鑰已過期。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="815"/>
        <source>3 -&gt; Key is no longer used</source>
        <translation>3 -&gt; 金鑰不再使用</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="827"/>
        <source>Revocation Failed</source>
        <translation>撤銷失敗</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="828"/>
        <source>Failed to revoke the subkey. Please try again.</source>
        <translation>撤銷子金鑰失敗。請再試一次。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="831"/>
        <source>Revocation Successful</source>
        <translation>撤銷成功</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="832"/>
        <source>The subkey has been successfully revoked.</source>
        <translation>子金鑰已成功撤銷。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="119"/>
        <source>New Subkey...</source>
        <translation>新子金鑰…</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="123"/>
        <source>Add ADSK(s)...</source>
        <translation>新增 ADSK…</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="126"/>
        <source>Add</source>
        <translation>新增</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="138"/>
        <source>Actions for the selected keys</source>
        <translation>所選金鑰的操作</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="146"/>
        <source>Export...</source>
        <translation>匯出…</translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="474"/>
        <source>%n Keys Selected</source>
        <translation>
            <numerusform>已選取 %n 個金鑰</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="563"/>
        <source>Set Expiry...</source>
        <translation>設定到期日…</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="567"/>
        <source>Delete...</source>
        <translation>刪除…</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="571"/>
        <source>Revoke...</source>
        <translation>吊銷…</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="711"/>
        <source>Subkeys of a version 6 key cannot be exported without the primary key yet.</source>
        <translation>版本 6 金鑰的子金鑰目前仍無法在沒有主金鑰的情況下匯出。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="767"/>
        <source>Export Subkeys</source>
        <translation>匯出子金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="769"/>
        <source>Export the private subkey without the primary key?</source>
        <translation>要在沒有主金鑰的情況下匯出子金鑰的私鑰嗎？</translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="770"/>
        <source>Export %n private subkeys without the primary key?</source>
        <translation>
            <numerusform>要在沒有主金鑰的情況下匯出 %n 個子金鑰的私鑰嗎？</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="774"/>
        <source>The primary key&apos;s secret is left out: whoever holds the file can sign and decrypt with the exported subkeys, but cannot certify or change this key. Handle the file with care.</source>
        <translation>未包含主金鑰的私鑰部分：任何持有該檔案的人都能使用匯出的子金鑰進行簽署與解密，但無法認證或變更此金鑰。請謹慎處理該檔案。</translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="811"/>
        <source>&lt;h3&gt;You are about to delete %n subkeys:&lt;/h3&gt;&lt;br /&gt;&lt;b&gt;KeyID:&lt;/b&gt; %1&lt;br /&gt;&lt;br /&gt;This action is irreversible. Please confirm.</source>
        <translation>
            <numerusform>&lt;h3&gt;您即將刪除 %n 個子金鑰：&lt;/h3&gt;&lt;br&gt;&lt;b&gt;金鑰 ID：&lt;/b&gt; %1&lt;br&gt;&lt;br&gt;此操作無法復原。請確認。</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="830"/>
        <source>Deleting Subkey</source>
        <translation>刪除子金鑰</translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="853"/>
        <source>%n subkeys have been deleted.</source>
        <translation>
            <numerusform>%n 個子金鑰已刪除。</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="924"/>
        <source>&lt;h3&gt;Revoke Subkey Confirmation&lt;/h3&gt;&lt;br /&gt;&lt;b&gt;KeyID:&lt;/b&gt; %1&lt;br /&gt;&lt;br /&gt;Revoking these %n subkeys will make them permanently unusable. This action is &lt;b&gt;irreversible&lt;/b&gt;.&lt;br /&gt;Are you sure you want to revoke them?</source>
        <translation>
            <numerusform>&lt;h3&gt;吊銷子金鑰確認&lt;/h3&gt;&lt;br /&gt;&lt;b&gt;金鑰 ID：&lt;/b&gt; %1&lt;br /&gt;&lt;br /&gt;吊銷這 %n 個子金鑰將使其永久無法使用。此操作&lt;b&gt;無法復原&lt;/b&gt;。&lt;br /&gt;您確定要吊銷它們嗎？</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="951"/>
        <source>Revoking Subkey</source>
        <translation>吊銷子金鑰</translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="970"/>
        <source>%n subkeys have been revoked.</source>
        <translation>
            <numerusform>%n 個子金鑰已吊銷。</numerusform>
        </translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::KeyPairUIDTab</name>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="65"/>
        <source>New UID</source>
        <translation>新增使用者識別碼</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="80"/>
        <source>UIDs</source>
        <translation>使用者識別碼</translation>
    </message>
    <message>
        <source>Signature of Selected UID</source>
        <translation type="vanished">所選使用者識別碼的簽章</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="143"/>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="166"/>
        <source>Name</source>
        <translation>姓名</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="143"/>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="166"/>
        <source>Email</source>
        <translation>電子郵件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="143"/>
        <source>Comment</source>
        <translation>註解</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="143"/>
        <source>Index</source>
        <translation>索引</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="166"/>
        <source>Key ID</source>
        <translation>金鑰 ID</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="166"/>
        <source>Create Date</source>
        <translation>建立日期</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="167"/>
        <source>Expired Date</source>
        <translation>過期日期</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="295"/>
        <source>Never Expires</source>
        <translation>永不過期</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="328"/>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="338"/>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="513"/>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="525"/>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="592"/>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="613"/>
        <source>Invalid Operation</source>
        <translation>無效的操作</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="329"/>
        <source>This is the only UID of a version 4 key. OpenPGP allows a key without UIDs, but a version 4 key keeps its usage, expiry and preferences in its UID self-signatures, so GpgFrontend could no longer use this key to sign or encrypt. Add another UID first if you want to replace this one.</source>
        <translation>這是一個版本 4 金鑰的唯一使用者 ID。OpenPGP 允許沒有使用者 ID 的金鑰，但版本 4 金鑰將其用途、有效期限和偏好設定保存在使用者 ID 的自我簽章中，因此刪除後 GpgFrontend 將無法再使用此金鑰進行簽署或加密。如需取代此使用者 ID，請先新增另一個。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="347"/>
        <source>Are you sure that you want to delete the following UID?</source>
        <translation>您確定要刪除下列使用者 ID 嗎？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="368"/>
        <source>Successfully deleted the UID.</source>
        <translation>已成功刪除 UID。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="372"/>
        <source>Deleting UID</source>
        <translation>刪除 UID</translation>
    </message>
    <message>
        <source>Successfully set the Primary UID.</source>
        <translation type="vanished">已成功設定主要 UID。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="412"/>
        <source>Setting Primary UID</source>
        <translation>設定主要 UID</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="437"/>
        <source>Certify User ID...</source>
        <translation>認證使用者 ID...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="502"/>
        <source>Revoke Certification...</source>
        <translation>撤銷認證...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="514"/>
        <source>Please select a certification before doing this operation.</source>
        <translation>請先選擇一個認證，再執行此操作。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="526"/>
        <source>To revoke the certification made by %1, you need its private key in the local database.</source>
        <translation>若要撤銷 %1 所做的認證，您需要本機資料庫中的私鑰。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="539"/>
        <source>Revoke Certification</source>
        <translation>撤銷認證</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="541"/>
        <source>Are you sure that you want to revoke the following certification?</source>
        <translation>您確定要撤銷下列認證嗎？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="565"/>
        <source>The certification has been revoked.</source>
        <translation>認證已撤銷。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="569"/>
        <source>Revoking Certification</source>
        <translation>正在撤銷認證</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="599"/>
        <source>&lt;h3&gt;Revoke UID Confirmation&lt;/h3&gt;&lt;br /&gt;&lt;b&gt;UID:&lt;/b&gt; %1&lt;br /&gt;&lt;br /&gt;Revoking a UID will make it permanently unusable. This action is &lt;b&gt;irreversible&lt;/b&gt;.&lt;br /&gt;Are you sure you want to revoke this UID?</source>
        <translation>&lt;h3&gt;撤銷使用者 ID 確認&lt;/h3&gt;&lt;br /&gt;&lt;b&gt;使用者 ID：&lt;/b&gt; %1&lt;br /&gt;&lt;br /&gt;撤銷使用者 ID 將使其永久無法使用。此操作&lt;b&gt;無法復原&lt;/b&gt;。&lt;br /&gt;您確定要撤銷此使用者 ID 嗎？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="619"/>
        <source>0 -&gt; No Reason.</source>
        <translation>0 -&gt; 無原因。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="619"/>
        <source>4 -&gt; User ID is no longer valid.</source>
        <translation>4 -&gt; 使用者 ID 不再有效。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="634"/>
        <source>Revocation Failed</source>
        <translation>撤銷失敗</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="635"/>
        <source>Failed to revoke the UID. Please try again.</source>
        <translation>撤銷使用者 ID 失敗。請再試一次。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="639"/>
        <source>Revocation Successful</source>
        <translation>撤銷成功</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="640"/>
        <source>The UID has been successfully revoked.</source>
        <translation>該使用者 ID 已成功撤銷。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="644"/>
        <source>Revoking UID</source>
        <translation>撤銷 UID</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="367"/>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="564"/>
        <source>Successful Operation</source>
        <translation>操作成功</translation>
    </message>
    <message>
        <source>Successfully added a new UID.</source>
        <translation type="vanished">已成功新增使用者 ID。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="361"/>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="405"/>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="557"/>
        <source>Operation Failed</source>
        <translation>操作失敗</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="406"/>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="558"/>
        <source>An error occurred during the operation.</source>
        <translation>操作期間發生錯誤。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="339"/>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="614"/>
        <source>Cannot delete the Primary UID.</source>
        <translation>無法刪除主要使用者 ID。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="91"/>
        <source>Certifications of Selected User ID</source>
        <translation>所選使用者 ID 的認證</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="344"/>
        <source>Deleting UIDs</source>
        <translation>正在刪除使用者 ID</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="349"/>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="392"/>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="544"/>
        <source>The action can not be undone.</source>
        <translation>此操作無法復原。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="362"/>
        <source>An error occurred during the delete %1 operation.</source>
        <translation>執行刪除 %1 操作時發生錯誤。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="389"/>
        <source>Set Primary UID</source>
        <translation>設定主要使用者 ID</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="390"/>
        <source>Are you sure that you want to set the Primary UID to?</source>
        <translation>您確定要將此設定為主要使用者 ID 嗎？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="434"/>
        <source>Set As Primary</source>
        <translation>設為主要</translation>
    </message>
    <message>
        <source>Sign UID</source>
        <translation type="vanished">簽章使用者 ID</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="440"/>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="606"/>
        <source>Revoke UID</source>
        <translation>撤銷使用者 ID</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="443"/>
        <source>Delete UID</source>
        <translation>刪除使用者 ID</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="593"/>
        <source>Please select one UID before doing this operation.</source>
        <translation>執行此操作前，請先選擇一個使用者 ID。</translation>
    </message>
    <message>
        <source>Delete(Revoke) Key Signature</source>
        <translation type="vanished">刪除（撤銷）金鑰簽章</translation>
    </message>
    <message>
        <source>Please select one Key Signature before doing this operation.</source>
        <translation type="vanished">執行此操作前，請先選擇一個金鑰簽章。</translation>
    </message>
    <message>
        <source>To delete the signature, you need to have its corresponding public key in the local database.</source>
        <translation type="vanished">若要刪除該簽章，您必須在本地資料庫中擁有其對應的公開金鑰。</translation>
    </message>
    <message>
        <source>Deleting Key Signature</source>
        <translation type="vanished">正在刪除金鑰簽章</translation>
    </message>
    <message>
        <source>Are you sure that you want to delete the following signature?</source>
        <translation type="vanished">您確定要刪除下列簽章嗎？</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::KeySetExpireDateDialog</name>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeySetExpireDateDialog.cpp" line="123"/>
        <source>1 year</source>
        <translation>1 年</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeySetExpireDateDialog.cpp" line="123"/>
        <source>%1 years</source>
        <translation>%1 年</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeySetExpireDateDialog.cpp" line="126"/>
        <source>1 month</source>
        <translation>1 個月</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeySetExpireDateDialog.cpp" line="126"/>
        <source>%1 months</source>
        <translation>%1 個月</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeySetExpireDateDialog.cpp" line="130"/>
        <source>1 day</source>
        <translation>1 天</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeySetExpireDateDialog.cpp" line="130"/>
        <source>%1 days</source>
        <translation>%1 天</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeySetExpireDateDialog.cpp" line="133"/>
        <source>, </source>
        <translation>，</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeySetExpireDateDialog.cpp" line="150"/>
        <source>Subkey Expiration Date</source>
        <translation>子金鑰到期日</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeySetExpireDateDialog.cpp" line="151"/>
        <source>Key Expiration Date</source>
        <translation>金鑰到期日</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeySetExpireDateDialog.cpp" line="158"/>
        <source>The subkey can no longer sign or encrypt after this moment. You can extend it again later.</source>
        <translation>此後子金鑰無法再簽署或加密。您之後可以再次延長。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeySetExpireDateDialog.cpp" line="160"/>
        <source>The key can no longer sign or encrypt after this moment. You can extend it again later.</source>
        <translation>此後金鑰無法再簽署或加密。您之後可以再次延長。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeySetExpireDateDialog.cpp" line="199"/>
        <source>Validity Period</source>
        <translation>有效期限</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeySetExpireDateDialog.cpp" line="200"/>
        <source>Expires On</source>
        <translation>到期日</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeySetExpireDateDialog.cpp" line="236"/>
        <source>Currently set to never expire.</source>
        <translation>目前設定為永不過期。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeySetExpireDateDialog.cpp" line="241"/>
        <source>Currently expired since %1.</source>
        <translation>自 %1 起已過期。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeySetExpireDateDialog.cpp" line="243"/>
        <source>Currently expires %1 · %2 left</source>
        <translation>目前於 %1 到期，剩餘 %2</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeySetExpireDateDialog.cpp" line="257"/>
        <source>Modify Subkey Expiration Date</source>
        <translation>修改子金鑰到期日期</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeySetExpireDateDialog.cpp" line="258"/>
        <source>Modify Key Expiration Date</source>
        <translation>修改金鑰到期日期</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeySetExpireDateDialog.cpp" line="281"/>
        <source>Will never expire.</source>
        <translation>永不過期。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeySetExpireDateDialog.cpp" line="283"/>
        <source>The expiration date must be in the future.</source>
        <translation>到期日期必須在未來。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeySetExpireDateDialog.cpp" line="285"/>
        <source>Valid for %1 — until %2</source>
        <translation>有效期 %1 — 至 %2</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeySetExpireDateDialog.cpp" line="332"/>
        <source>Success</source>
        <translation>成功</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeySetExpireDateDialog.cpp" line="333"/>
        <source>The expire date of the key pair has been updated.</source>
        <translation>金鑰對的到期日已更新。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeySetExpireDateDialog.cpp" line="346"/>
        <source>Failure</source>
        <translation>失敗</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeySetExpireDateDialog.cpp" line="347"/>
        <source>Failed to update the expire date of the key pair.</source>
        <translation>更新金鑰對的到期日失敗。</translation>
    </message>
    <message>
        <source>Modified Expiration Date (Local Time)</source>
        <translation type="vanished">修改後的到期日（本地時間）</translation>
    </message>
    <message>
        <source>No Expiration</source>
        <translation type="vanished">無到期日</translation>
    </message>
    <message>
        <source>Modified Expiration Date</source>
        <translation type="vanished">修改後的到期日</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeySetExpireDateDialog.h" line="120"/>
        <source>Custom Date</source>
        <translation>自訂日期</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeySetExpireDateDialog.h" line="121"/>
        <source>3 Months</source>
        <translation>3 個月</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeySetExpireDateDialog.h" line="123"/>
        <source>6 Months</source>
        <translation>6 個月</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeySetExpireDateDialog.h" line="125"/>
        <source>1 Year</source>
        <translation>1 年</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeySetExpireDateDialog.h" line="127"/>
        <source>2 Years</source>
        <translation>2 年</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeySetExpireDateDialog.h" line="129"/>
        <source>5 Years</source>
        <translation>5 年</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeySetExpireDateDialog.h" line="131"/>
        <source>10 Years</source>
        <translation>10 年</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeySetExpireDateDialog.h" line="133"/>
        <source>Never Expires</source>
        <translation>永不過期</translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/dialog/keypair_details/KeySetExpireDateDialog.cpp" line="169"/>
        <source>The %n selected subkeys can no longer sign or encrypt after this moment. You can extend them again later.</source>
        <translation>
            <numerusform>所選的 %n 個子金鑰在此之後將無法再簽署或加密。您之後可以再次延長。</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeySetExpireDateDialog.cpp" line="252"/>
        <source>The selected subkeys currently expire at different times.</source>
        <translation>所選的子金鑰目前的到期時間各不相同。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeySetExpireDateDialog.cpp" line="349"/>
        <source>Updating Expiry</source>
        <translation>正在更新到期時間</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::KeyTableEmptyState</name>
    <message>
        <location filename="../../../../src/ui/widgets/KeyTableEmptyState.cpp" line="57"/>
        <source>No keys yet.

Use Key ▸ Generate Key to make one, or Key ▸ Import Key to bring in one you already have.</source>
        <translation>尚未有金鑰。

使用「金鑰 ▸ 產生金鑰」來建立，或使用「金鑰 ▸ 匯入金鑰」匯入您已有的金鑰。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyTableEmptyState.cpp" line="63"/>
        <source>No key matches &quot;%1&quot;.

Clear the search to see every key again.</source>
        <translation>無金鑰符合「%1」。

清除搜尋即可再次查看所有金鑰。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyTableEmptyState.cpp" line="70"/>
        <source>This category has no keys yet.

Right-click a key in another tab and use Category to file it here.</source>
        <translation>此類別尚未有金鑰。

在其他分頁中右鍵點選金鑰，使用「類別」將其歸檔至此。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyTableEmptyState.cpp" line="76"/>
        <source>No key in this keyring belongs in this tab.</source>
        <translation>此金鑰環中無金鑰屬於此分頁。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::KeyUIDSignDialog</name>
    <message>
        <source>Signers</source>
        <translation type="vanished">簽章者</translation>
    </message>
    <message>
        <source>Expire Date</source>
        <translation type="vanished">過期日期</translation>
    </message>
    <message>
        <source>Sign For Key&apos;s UID(s)</source>
        <translation type="vanished">為金鑰的 UID 簽章</translation>
    </message>
    <message>
        <source>Unsuccessful Operation</source>
        <translation type="vanished">操作失敗</translation>
    </message>
    <message>
        <source>Signature operation failed for UID %1</source>
        <translation type="vanished">UID %1 的簽章操作失敗</translation>
    </message>
    <message>
        <source>Operation Complete</source>
        <translation type="vanished">操作完成</translation>
    </message>
    <message>
        <source>The signature operation of the UID is complete</source>
        <translation type="vanished">UID 的簽章操作已完成</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyUIDSignDialog.cpp" line="67"/>
        <source>Certify Key</source>
        <translation>認證金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyUIDSignDialog.cpp" line="67"/>
        <source>Certify User ID</source>
        <translation>認證使用者 ID</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyUIDSignDialog.cpp" line="78"/>
        <source>Say that you have checked this key belongs to the person it names. Compare the fingerprint with them first, in person or over a channel you trust.</source>
        <translation>表示您已確認此金鑰屬於其指定的人員。請先親自或透過您信任的管道，與對方比對指紋。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyUIDSignDialog.cpp" line="95"/>
        <source>Key</source>
        <translation>金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyUIDSignDialog.cpp" line="95"/>
        <source>User ID</source>
        <translation>使用者 ID</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyUIDSignDialog.cpp" line="99"/>
        <source>All %1 user IDs of this key are certified.</source>
        <translation>此金鑰的所有 %1 個使用者 ID 都已認證。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyUIDSignDialog.cpp" line="111"/>
        <source>Fingerprint</source>
        <translation>指紋</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyUIDSignDialog.cpp" line="113"/>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyUIDSignDialog.cpp" line="231"/>
        <source>Certifying</source>
        <translation>認證中</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyUIDSignDialog.cpp" line="121"/>
        <source>Certifying Keys</source>
        <translation>正在認證金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyUIDSignDialog.cpp" line="131"/>
        <source>None of your private keys can certify. A key needs its primary secret key, and must not be expired, revoked or disabled.</source>
        <translation>您的私鑰都無法進行認證。金鑰需要其主私鑰，且必須未過期、未吊銷或未停用。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyUIDSignDialog.cpp" line="137"/>
        <source>Certify with</source>
        <translation>使用金鑰認證</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyUIDSignDialog.cpp" line="149"/>
        <source>Expires</source>
        <translation>到期</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyUIDSignDialog.cpp" line="154"/>
        <source>Certify</source>
        <translation>認證</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyUIDSignDialog.cpp" line="178"/>
        <source>No Key Selected</source>
        <translation>沒有選取金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyUIDSignDialog.cpp" line="179"/>
        <source>Please check the key to certify with.</source>
        <translation>請確認要用來認證的金鑰。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyUIDSignDialog.cpp" line="208"/>
        <source>Certification Failed</source>
        <translation>認證失敗</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyUIDSignDialog.cpp" line="209"/>
        <source>Failed to certify %1.</source>
        <translation>無法認證 %1。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyUIDSignDialog.cpp" line="221"/>
        <source>Certification Complete</source>
        <translation>認證完成</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyUIDSignDialog.cpp" line="223"/>
        <source>%1 has been certified.</source>
        <translation>%1 已通過認證。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::KeysPicker</name>
    <message>
        <location filename="../../../../src/ui/dialog/KeysPicker.cpp" line="66"/>
        <source>Default</source>
        <translation>預設</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeysPicker.cpp" line="74"/>
        <source>Only Public Key</source>
        <translation>僅公開金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeysPicker.cpp" line="78"/>
        <source>Has Private Key</source>
        <translation>擁有私密金鑰</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::LogViewDialog</name>
    <message>
        <location filename="../../../../src/ui/dialog/LogViewDialog.cpp" line="92"/>
        <location filename="../../../../src/ui/dialog/LogViewDialog.cpp" line="96"/>
        <source>Application Logs</source>
        <translation>應用程式日誌</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/LogViewDialog.cpp" line="102"/>
        <source>No entries</source>
        <translation>無記錄</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/LogViewDialog.cpp" line="112"/>
        <source>Filter logs…</source>
        <translation>篩選日誌…</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/LogViewDialog.cpp" line="130"/>
        <source>Refresh</source>
        <translation>重新整理</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/LogViewDialog.cpp" line="131"/>
        <source>Copy</source>
        <translation>複製</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/LogViewDialog.cpp" line="132"/>
        <source>Save</source>
        <translation>儲存</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/LogViewDialog.cpp" line="133"/>
        <source>Clear View</source>
        <translation>清除檢視</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/LogViewDialog.cpp" line="134"/>
        <source>Close</source>
        <translation>關閉</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/LogViewDialog.cpp" line="137"/>
        <source>Auto Refresh</source>
        <translation>自動重新整理</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/LogViewDialog.cpp" line="249"/>
        <source>%1 entries</source>
        <translation>%1 筆記錄</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/LogViewDialog.cpp" line="260"/>
        <source>Save Logs</source>
        <translation>儲存日誌</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/LogViewDialog.cpp" line="263"/>
        <source>Text Files (*.txt);;All Files (*)</source>
        <translation>文字檔案 (*.txt);;所有檔案 (*)</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/LogViewDialog.cpp" line="269"/>
        <location filename="../../../../src/ui/dialog/LogViewDialog.cpp" line="280"/>
        <source>Save Failed</source>
        <translation>儲存失敗</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/LogViewDialog.cpp" line="270"/>
        <source>Unable to open file for writing.</source>
        <translation>無法開啟檔案以進行寫入。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/LogViewDialog.cpp" line="281"/>
        <source>Failed to save the log file.</source>
        <translation>無法儲存日誌檔案。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/LogViewDialog.cpp" line="285"/>
        <source>Saved</source>
        <translation>已儲存</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/LogViewDialog.cpp" line="286"/>
        <source>Logs have been saved successfully.</source>
        <translation>日誌已成功儲存。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::Lua::NativeSettingsPage</name>
    <message>
        <location filename="../../../../src/ui/lua/LuaMounts.cpp" line="192"/>
        <source>The module that provided this page is no longer active.</source>
        <translation>提供此頁面的模組已不再啟用。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::MainWindow</name>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindow.cpp" line="175"/>
        <source>GUI Pinentry Not Found</source>
        <translation>找不到圖形化 Pinentry</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindow.cpp" line="176"/>
        <source>No suitable *graphical* Pinentry program was found on your system.

Please install a GUI-based Pinentry (e.g., &apos;pinentry-qt&apos;, &apos;pinentry-gnome3&apos;, or &apos;pinentry-mac&apos; on macOS).

Without a GUI Pinentry, GnuPG cannot prompt you for passwords or passphrases.

After installing it, please restart GpgFrontend. The configuration file will be updated automatically.</source>
        <translation>您的系統中找不到合適的「圖形化」Pinentry 程式。

請安裝圖形介面的 Pinentry（例如 macOS 上的 &apos;pinentry-qt&apos;、&apos;pinentry-gnome3&apos; 或 &apos;pinentry-mac&apos;）。

若沒有圖形化 Pinentry，GnuPG 將無法提示您輸入密碼或通行片語。

安裝完成後，請重新啟動 GpgFrontend。設定檔將會自動更新。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindow.cpp" line="202"/>
        <source>Add To Category</source>
        <translation>加入類別</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindow.cpp" line="287"/>
        <location filename="../../../../src/ui/main_window/MainWindow.cpp" line="290"/>
        <source>A critical error occurred while loading GpgFrontend.</source>
        <translation>載入 GpgFrontend 時發生嚴重錯誤。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindow.cpp" line="289"/>
        <source>Loading Failed</source>
        <translation>載入失敗</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindow.cpp" line="470"/>
        <source>Remove From This Category</source>
        <translation>從此類別移除</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindow.cpp" line="504"/>
        <source>New Category...</source>
        <translation>新增類別...</translation>
    </message>
    <message>
        <source>New Category</source>
        <translation type="vanished">新增類別</translation>
    </message>
    <message>
        <source>Category name:</source>
        <translation type="vanished">類別名稱：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindow.cpp" line="537"/>
        <source>Name: %1</source>
        <translation>名稱：%1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindow.cpp" line="538"/>
        <source>Path: %1</source>
        <translation>路徑：%1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindow.cpp" line="551"/>
        <source>Invalid Key Databases</source>
        <translation>無效的金鑰資料庫</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindow.cpp" line="556"/>
        <source>Detected %1 invalid key database(s).</source>
        <translation>偵測到 %1 個無效的金鑰資料庫。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindow.cpp" line="559"/>
        <source>The application cannot load these databases. Please review the details below and fix the issues in the GnuPG Controller.</source>
        <translation>應用程式無法載入這些資料庫。請檢閱下方的詳細資訊，並在 GnuPG 控制器中修復這些問題。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="109"/>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="251"/>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="290"/>
        <source>Error</source>
        <translation>錯誤</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="269"/>
        <source>Warning</source>
        <translation>警告</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="316"/>
        <source>Invalid KeyPair</source>
        <translation>無效的金鑰對</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="332"/>
        <source>The selected keypair cannot be used for encryption.</source>
        <translation>所選的金鑰對無法用於加密。</translation>
    </message>
    <message>
        <source>Instant Messaging</source>
        <translation type="vanished">即時通訊</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="736"/>
        <source>Encoding</source>
        <translation>編碼</translation>
    </message>
    <message>
        <source>Container Format</source>
        <translation type="vanished">容器格式</translation>
    </message>
    <message>
        <source>Message Book</source>
        <translation type="vanished">訊息簿</translation>
    </message>
    <message>
        <source>Shared phrase (Argon2id)</source>
        <translation type="vanished">共享片語 (Argon2id)</translation>
    </message>
    <message>
        <source>Default — no shared phrase set</source>
        <translation type="vanished">預設 — 未設定共享片語</translation>
    </message>
    <message>
        <source>Book Fingerprint</source>
        <translation type="vanished">訊息簿指紋</translation>
    </message>
    <message>
        <source>Set a Phrase</source>
        <translation type="vanished">設定短語</translation>
    </message>
    <message>
        <source>Settings → Instant Messaging</source>
        <translation type="vanished">設定 → 即時通訊</translation>
    </message>
    <message>
        <source>OpenPGP Payload</source>
        <translation type="vanished">OpenPGP 負載</translation>
    </message>
    <message>
        <source>%1 bytes</source>
        <translation type="vanished">%1 位元組</translation>
    </message>
    <message>
        <source>Token Length</source>
        <translation type="vanished">令牌長度</translation>
    </message>
    <message>
        <source>%1 characters</source>
        <translation type="vanished">%1 個字元</translation>
    </message>
    <message>
        <source>Wire Overhead</source>
        <translation type="vanished">線路開銷</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="110"/>
        <source>Failed to finalize output file:

%1</source>
        <translation>無法完成輸出檔案：

%1</translation>
    </message>
    <message>
        <source>The operation succeeded, but GpgFrontend failed to finalize one or more output files.

Temporary output files have been cleaned up. Original files were kept unchanged.</source>
        <translation type="vanished">操作成功，但 GpgFrontend 無法完成一個或多個輸出檔案。

暫存輸出檔案已被清理。原始檔案保持不變。</translation>
    </message>
    <message>
        <source>The operation succeeded, but GpgFrontend failed to finalize one or more output files.

These output files were already written before the failure:
%1

The remaining temporary output files have been cleaned up.</source>
        <translation type="vanished">作業已成功，但 GpgFrontend 未能完成一個或多個輸出檔案。

以下輸出檔案在失敗前已經寫入：
%1

其餘暫存輸出檔案已清理。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="252"/>
        <source>Cannot read from the following files:

%1</source>
        <translation>無法讀取下列檔案：

%1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="265"/>
        <source>The target file &quot;%1&quot; already exists.

It will only be replaced after the operation succeeds.
Do you want to continue?</source>
        <translation>目標檔案 &quot;%1&quot; 已存在。

它僅會在操作成功後被取代。
您要繼續嗎？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="291"/>
        <source>Cannot write to the following files:

%1</source>
        <translation>無法寫入下列檔案：

%1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="318"/>
        <source>For example the Following Key:</source>
        <translation>例如以下金鑰：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="340"/>
        <source>Cannot Encrypt</source>
        <translation>無法加密</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="360"/>
        <source>Confirm Recipients</source>
        <translation>確認收件者</translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="363"/>
        <source>Encrypt to %n recipients?</source>
        <translation>
            <numerusform>要加密給 %n 位收件者嗎？</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="364"/>
        <source>Each recipient will be able to see the key IDs of all the others.</source>
        <translation>每個收件者都能看到所有其他收件者的金鑰 ID。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="386"/>
        <source>Mixed Recipient Types</source>
        <translation>混合的收件者類型</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="388"/>
        <source>Some recipients use post-quantum encryption and others do not.</source>
        <translation>部分收件者使用後量子加密，其他收件者則沒有。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="396"/>
        <source>Encrypt Anyway</source>
        <translation>仍要加密</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="409"/>
        <source>Key Databases Changed</source>
        <translation>金鑰資料庫已變更</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="410"/>
        <source>The key databases changed while this operation was being prepared, so it was not started. Please check the selected keys and try again.</source>
        <translation>準備此操作期間金鑰資料庫已變更，因此操作未啟動。請檢查所選金鑰並再試一次。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="504"/>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="706"/>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="922"/>
        <location filename="../../../../src/ui/main_window/MainWindowSlotFunction.cpp" line="493"/>
        <source>Encrypting</source>
        <translation>加密中</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="556"/>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="565"/>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="944"/>
        <location filename="../../../../src/ui/main_window/MainWindowSlotFunction.cpp" line="428"/>
        <source>Decrypting</source>
        <translation>解密中</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="763"/>
        <location filename="../../../../src/ui/main_window/MainWindowSlotFunction.cpp" line="668"/>
        <source>The current tab has no text document to receive the result.</source>
        <translation>目前的分頁沒有可接收結果的文字文件。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="305"/>
        <source>No Key Checked</source>
        <translation>未勾選金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="306"/>
        <source>Please check the key in the key toolbox on the right.</source>
        <translation>請勾選右側金鑰工具箱中的金鑰。</translation>
    </message>
    <message>
        <source>No Message Book Phrase Set</source>
        <translation type="vanished">未設定訊息書短語</translation>
    </message>
    <message>
        <source>You have not set a Message Book phrase.</source>
        <translation type="vanished">您尚未設定訊息書短語。</translation>
    </message>
    <message>
        <source>Instant messages are hidden using a shared &quot;Message Book&quot;. Without a phrase, GpgFrontend falls back to the built-in default book and that book ships in every copy of the program. It hides the format from a simple scanner, but anyone who knows GpgFrontend can still recognise your message for what it is.

Your message is OpenPGP-encrypted either way; what is at stake here is only whether it is recognisable as an encrypted message at all.

To get that, set a phrase and share it privately with the person you are writing to. You must both use exactly the same one.</source>
        <translation type="vanished">即時訊息是透過共享的「訊息書」來隱藏的。若無短語，GpgFrontend 會退回使用內建的預設書，而該書包含在程式的每個副本中。它可對簡單的掃描器隱藏格式，但任何了解 GpgFrontend 的人仍可辨識您的訊息的本質。

無論如何，您的訊息都是 OpenPGP 加密的；此處的關鍵僅在於它是否可被識別為加密訊息。

為達到此目的，請設定一個短語，並私下與您通訊的對象分享。你們雙方必須使用完全相同的短語。</translation>
    </message>
    <message>
        <source>Open Settings…</source>
        <translation type="vanished">開啟設定…</translation>
    </message>
    <message>
        <source>Continue with Default</source>
        <translation type="vanished">使用預設值繼續</translation>
    </message>
    <message>
        <source>Continue, Don&apos;t Ask Again</source>
        <translation type="vanished">繼續，不再詢問</translation>
    </message>
    <message>
        <source>Message Too Long</source>
        <translation type="vanished">訊息過長</translation>
    </message>
    <message>
        <source>This message is too long to send as an instant message.

The encrypted message is %1 bytes, and the instant-messaging format carries at most %2. Shorten the text, or send it as a normal OpenPGP message instead.</source>
        <translation type="vanished">此訊息過長，無法以即時訊息傳送。

加密後的訊息為 %1 位元組，而即時訊息格式最多承載 %2。請縮短文字，或改以一般 OpenPGP 訊息傳送。</translation>
    </message>
    <message>
        <source>Failed to prepare the instant message: the encrypted message could not be converted into a token.</source>
        <translation type="vanished">無法準備即時訊息：加密後的訊息無法轉換為權杖。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="723"/>
        <source>Encrypt Sign</source>
        <translation>加密簽署</translation>
    </message>
    <message>
        <source>Message encrypted and signed for instant messaging.</source>
        <translation type="vanished">訊息已加密並簽署，用於即時訊息。</translation>
    </message>
    <message>
        <source>Message encrypted for instant messaging.</source>
        <translation type="vanished">訊息已加密，用於即時訊息。</translation>
    </message>
    <message>
        <source>An Instant Messaging section followed by the OpenPGP result.</source>
        <translation type="vanished">即時訊息區段後接 OpenPGP 結果。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="793"/>
        <source>Checking Message</source>
        <translation>檢查訊息中</translation>
    </message>
    <message>
        <source>Preparing Instant Message</source>
        <translation type="vanished">準備即時訊息中</translation>
    </message>
    <message>
        <source>Failed to decrypt instant message.</source>
        <translation type="vanished">無法解密即時訊息。</translation>
    </message>
    <message>
        <source>Instant message decrypted (not signed).</source>
        <translation type="vanished">即時訊息已解密（未簽署）。</translation>
    </message>
    <message>
        <source>Instant message decrypted.</source>
        <translation type="vanished">即時訊息已解密。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="959"/>
        <source>The selected key contains a key that does not actually have a sign usage.</source>
        <translation>所選金鑰包含一個實際上不具備簽章用途的金鑰。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="534"/>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="992"/>
        <location filename="../../../../src/ui/main_window/MainWindowSlotFunction.cpp" line="528"/>
        <source>Signing</source>
        <translation>簽章中</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="391"/>
        <source>The message key is encrypted to every recipient, so anyone able to break the classical recipients&apos; encryption can read the whole message: the post-quantum protection does not hold for it. To keep that protection, encrypt separately for the post-quantum recipients.</source>
        <translation>訊息金鑰會為每位收件者分別加密，因此能夠破解傳統收件者加密的人可以讀取整封訊息：後量子保護對它不再成立。如需保留這項保護，請為後量子收件者另行加密。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="634"/>
        <source>Decrypt Verify</source>
        <translation>解密並驗證</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="749"/>
        <source>The encoder did not return text.</source>
        <translation>編碼器未回傳文字。</translation>
    </message>
    <message>
        <source>Message encrypted, signed and encoded.</source>
        <translation type="vanished">訊息已加密、簽署並編碼。</translation>
    </message>
    <message>
        <source>Message encrypted and encoded.</source>
        <translation type="vanished">訊息已加密並編碼。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="811"/>
        <source>The message could not be decoded.</source>
        <translation>訊息無法解碼。</translation>
    </message>
    <message>
        <source>Failed to decrypt the decoded message.</source>
        <translation type="vanished">解碼後的訊息解密失敗。</translation>
    </message>
    <message>
        <source>Decoded message decrypted (not signed).</source>
        <translation type="vanished">已解碼訊息已解密（未簽章）。</translation>
    </message>
    <message>
        <source>Decoded message decrypted.</source>
        <translation type="vanished">已解碼訊息已解密。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="1018"/>
        <source>File to be Verified</source>
        <translation>待驗證檔案</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="1019"/>
        <source>Please provide An ABSOLUTE Path 
If Data And Signature is COMBINED within a single file, KEEP THIS EMPTY: </source>
        <translation>請提供絕對路徑
若資料與簽章合併於單一檔案中，請保持空白：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="579"/>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="1045"/>
        <location filename="../../../../src/ui/main_window/MainWindowSlotFunction.cpp" line="455"/>
        <source>Verifying</source>
        <translation>驗證中</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="624"/>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="706"/>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="1084"/>
        <location filename="../../../../src/ui/main_window/MainWindowSlotFunction.cpp" line="584"/>
        <source>Encrypting and Signing</source>
        <translation>加密並簽章</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="643"/>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="656"/>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="1107"/>
        <location filename="../../../../src/ui/main_window/MainWindowSlotFunction.cpp" line="603"/>
        <source>Decrypting and Verifying</source>
        <translation>解密並驗證</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowSlotFunction.cpp" line="276"/>
        <source>Missing Keys</source>
        <translation>遺失金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowSlotFunction.cpp" line="277"/>
        <source>Some signatures cannot be verified because the corresponding keys are missing.

The following fingerprints are missing:
%1

Would you like to fetch these keys from the key server?</source>
        <translation>由於遺失對應金鑰，部分簽章無法驗證。

遺失下列指紋的金鑰：
%1

您想要從金鑰伺服器擷取這些金鑰嗎？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowSlotFunction.cpp" line="297"/>
        <source>Verification Incomplete</source>
        <translation>驗證未完成</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowSlotFunction.cpp" line="298"/>
        <source>Verification was incomplete due to missing keys. You can manually import the keys later.</source>
        <translation>由於遺失金鑰，驗證未完成。您可以稍後手動匯入這些金鑰。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowSlotFunction.cpp" line="152"/>
        <source>Localize</source>
        <translation>在地化</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowSlotFunction.cpp" line="155"/>
        <source>UTC</source>
        <translation>UTC</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowSlotFunction.cpp" line="166"/>
        <source>Local Time</source>
        <translation>本地時間</translation>
    </message>
    <message>
        <source>OK</source>
        <translation type="vanished">確定</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="859"/>
        <location filename="../../../../src/ui/main_window/MainWindowSlotFunction.cpp" line="310"/>
        <source>No operation result available.</source>
        <translation>無可用的操作結果。</translation>
    </message>
    <message>
        <source>FAILED</source>
        <translation type="vanished">失敗</translation>
    </message>
    <message>
        <source>WARNING</source>
        <translation type="vanished">警告</translation>
    </message>
    <message>
        <source>Object: %1</source>
        <translation type="vanished">物件：%1</translation>
    </message>
    <message>
        <source>Summary</source>
        <translation type="vanished">摘要</translation>
    </message>
    <message>
        <source>Total operations: %1</source>
        <translation type="vanished">總操作數：%1</translation>
    </message>
    <message>
        <source>Failed objects: %1</source>
        <translation type="vanished">失敗物件數：%1</translation>
    </message>
    <message>
        <source>Warning objects: %1</source>
        <translation type="vanished">警告物件數：%1</translation>
    </message>
    <message>
        <source>Details</source>
        <translation type="vanished">詳細資訊</translation>
    </message>
    <message>
        <source>Email Operation Failed</source>
        <translation type="vanished">電子郵件操作失敗</translation>
    </message>
    <message>
        <source>The operation could not be completed. See the reason and suggested solutions below.</source>
        <translation type="vanished">無法完成操作。請參閱下方的原因與建議解決方案。</translation>
    </message>
    <message>
        <source>Report</source>
        <translation type="vanished">回報</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowSlotFunction.cpp" line="374"/>
        <source>Unsupported Operation</source>
        <translation>不支援的操作</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowSlotFunction.cpp" line="419"/>
        <source>The decrypt operation for the tab type &apos;%1&apos; is not supported.</source>
        <translation>不支援標籤類型 &apos;%1&apos; 的解密操作。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowSlotFunction.cpp" line="441"/>
        <source>The verify operation for the tab type &apos;%1&apos; is not supported.</source>
        <translation>不支援標籤類型 &apos;%1&apos; 的驗證操作。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowSlotFunction.cpp" line="473"/>
        <source>The encryption operation for the tab type &apos;%1&apos; is not supported.</source>
        <translation>不支援標籤類型 &apos;%1&apos; 的加密操作。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowSlotFunction.cpp" line="479"/>
        <location filename="../../../../src/ui/main_window/MainWindowSlotFunction.cpp" line="510"/>
        <location filename="../../../../src/ui/main_window/MainWindowSlotFunction.cpp" line="545"/>
        <location filename="../../../../src/ui/main_window/MainWindowSlotFunction.cpp" line="567"/>
        <source>No Key Selected</source>
        <translation>未選擇金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowSlotFunction.cpp" line="480"/>
        <source>Please select a key for encryption.</source>
        <translation>請選擇用於加密的金鑰。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowSlotFunction.cpp" line="502"/>
        <source>The sign operation for the tab type &apos;%1&apos; is not supported.</source>
        <translation>不支援標籤類型 &apos;%1&apos; 的簽章操作。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowSlotFunction.cpp" line="511"/>
        <location filename="../../../../src/ui/main_window/MainWindowSlotFunction.cpp" line="568"/>
        <source>Please select a key for signing this document.</source>
        <translation>請選擇用於簽署此文件的金鑰。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowSlotFunction.cpp" line="517"/>
        <location filename="../../../../src/ui/main_window/MainWindowSlotFunction.cpp" line="574"/>
        <source>Please select only one key to sign this document.</source>
        <translation>請僅選擇一個金鑰來簽署此文件。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowSlotFunction.cpp" line="537"/>
        <source>The encrypt and sign operation for the tab type &apos;%1&apos; is not supported.</source>
        <translation>不支援標籤類型 &apos;%1&apos; 的加密與簽章操作。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowSlotFunction.cpp" line="546"/>
        <source>Please select a key for encrypting this document.</source>
        <translation>請選擇用於加密此文件的金鑰。</translation>
    </message>
    <message>
        <source>Please select a key for encrypt the EML.</source>
        <translation type="vanished">請選擇用於加密 EML 的金鑰。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowSlotFunction.cpp" line="595"/>
        <source>The decrypt and verify operation for the tab type &apos;%1&apos; is not supported.</source>
        <translation>不支援標籤類型 &apos;%1&apos; 的解密與驗證操作。</translation>
    </message>
    <message>
        <source>Please select a key for signing the EML.</source>
        <translation type="vanished">請選擇用於簽署 EML 的金鑰。</translation>
    </message>
    <message>
        <source>Successful: %1</source>
        <translation type="vanished">成功：%1</translation>
    </message>
    <message>
        <source>Warnings: %1</source>
        <translation type="vanished">警告：%1</translation>
    </message>
    <message>
        <source>Failures: %1</source>
        <translation type="vanished">失敗：%1</translation>
    </message>
    <message>
        <source>Operation Failed</source>
        <translation type="vanished">操作失敗</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowSlotFunction.cpp" line="516"/>
        <location filename="../../../../src/ui/main_window/MainWindowSlotFunction.cpp" line="573"/>
        <source>Multiple Keys Selected</source>
        <translation>已選取多個金鑰</translation>
    </message>
    <message>
        <source>Please select only one key to sign the EML.</source>
        <translation type="vanished">請僅選擇一個金鑰來簽署 EML。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowCommands.cpp" line="336"/>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="92"/>
        <source>Save File</source>
        <translation>儲存檔案</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowCommands.cpp" line="337"/>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="93"/>
        <source>Save the current File</source>
        <translation>儲存目前檔案</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowCommands.cpp" line="340"/>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="98"/>
        <source>Save As</source>
        <translation>另存新檔</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowCommands.cpp" line="341"/>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="99"/>
        <source>Save the current File as...</source>
        <translation>將目前檔案另存為...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="104"/>
        <source>Print</source>
        <translation>列印</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="105"/>
        <source>Print Document</source>
        <translation>列印文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="122"/>
        <source>Manage Profiles...</source>
        <translation>管理設定檔...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="123"/>
        <source>See every profile on this computer, and open, rename or remove one</source>
        <translation>檢視此電腦上的所有設定檔，並可開啟、重新命名或移除其中一個</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="131"/>
        <source>New Profile...</source>
        <translation>新增設定檔...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="132"/>
        <source>Start an empty profile on this computer, with its own settings and keys</source>
        <translation>在此電腦上建立一個空的設定檔，包含其自身的設定和金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="138"/>
        <source>New Temporary Profile</source>
        <translation>新增臨時設定檔</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="139"/>
        <source>Start an empty, throwaway profile in a new window. Everything in it is destroyed when that window closes.</source>
        <translation>在新視窗中建立一個空的臨時設定檔。該視窗關閉時，其中的所有內容都會被銷毀。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="150"/>
        <source>Open Profile File...</source>
        <translation>開啟設定檔檔案...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="151"/>
        <source>Work inside a profile file, leaving it a file. Nothing is added to this computer, and your changes go back into the same file.</source>
        <translation>在設定檔檔案中工作，保持其為檔案形式。不會在此電腦上新增任何內容，您的變更會存回同一個檔案。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="162"/>
        <source>Import Profile File...</source>
        <translation>匯入設定檔檔案...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="163"/>
        <source>Copy a profile file into a new profile kept on this computer. The file is not used again afterwards.</source>
        <translation>將設定檔檔案複製到一個新的設定檔中，並保留在此電腦上。之後不再使用該檔案。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="169"/>
        <source>Export This Profile...</source>
        <translation>匯出此設定檔...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="170"/>
        <source>Write the profile this window is using out to a new profile file, to carry elsewhere or keep as a backup</source>
        <translation>將此視窗正在使用的設定檔寫入一個新的設定檔檔案，以便攜帶到其他地方或作為備份保留。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="176"/>
        <source>Quit</source>
        <translation>結束</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="177"/>
        <source>Quit Program</source>
        <translation>結束程式</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="181"/>
        <source>Undo</source>
        <translation>復原</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="182"/>
        <source>Undo Last Edit Action</source>
        <translation>復原上一個編輯動作</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="185"/>
        <source>Redo</source>
        <translation>重做</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="186"/>
        <source>Redo Last Edit Action</source>
        <translation>重做上一個編輯動作</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="189"/>
        <source>Zoom In</source>
        <translation>放大</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="190"/>
        <source>Zoom in</source>
        <translation>放大</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="194"/>
        <source>Zoom Out</source>
        <translation>縮小</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="195"/>
        <source>Zoom out</source>
        <translation>縮小</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="199"/>
        <source>Paste</source>
        <translation>貼上</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="200"/>
        <source>Paste Text From Clipboard</source>
        <translation>從剪貼簿貼上文字</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="204"/>
        <source>Cut</source>
        <translation>剪下</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="205"/>
        <source>Cut the current selection&apos;s contents to the clipboard</source>
        <translation>將目前選取的內容剪下至剪貼簿</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="210"/>
        <source>Copy</source>
        <translation>複製</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="211"/>
        <source>Copy the current selection&apos;s contents to the clipboard</source>
        <translation>將目前選取的內容複製到剪貼簿</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="215"/>
        <source>Quote</source>
        <translation>引用</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="216"/>
        <source>Quote whole text</source>
        <translation>引用全文</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="220"/>
        <source>Select All</source>
        <translation>全選</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="221"/>
        <source>Select the whole text</source>
        <translation>選取全文</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="225"/>
        <source>Find</source>
        <translation>尋找</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="226"/>
        <source>Find a word</source>
        <translation>尋找單字</translation>
    </message>
    <message>
        <source>Right-to-Left</source>
        <translation type="vanished">由右至左</translation>
    </message>
    <message>
        <source>Lay this tab&apos;s text out from right to left, the way Arabic, Hebrew and Persian read</source>
        <translation type="vanished">將此分頁的文字從右到左排列，如同阿拉伯語、希伯來語和波斯語的閱讀方式</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="230"/>
        <source>Remove spacing</source>
        <translation>移除間距</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="232"/>
        <source>Remove double linebreaks, e.g. in pasted text from Web Mailer</source>
        <translation>移除雙換行符號，例如從網頁郵件貼上的文字</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowCommands.cpp" line="390"/>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="237"/>
        <source>Settings</source>
        <translation>設定</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowCommands.cpp" line="391"/>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="238"/>
        <source>Open settings dialog</source>
        <translation>開啟設定對話框</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowCommands.cpp" line="350"/>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="369"/>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="723"/>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="247"/>
        <source>Encrypt</source>
        <translation>加密</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowCommands.cpp" line="351"/>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="248"/>
        <source>Encrypt Message</source>
        <translation>加密訊息</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowCommands.cpp" line="368"/>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="255"/>
        <source>Encrypt and Sign Message</source>
        <translation>加密並簽章訊息</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowCommands.cpp" line="354"/>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="547"/>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="261"/>
        <source>Decrypt</source>
        <translation>解密</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowCommands.cpp" line="355"/>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="262"/>
        <source>Decrypt Message</source>
        <translation>解密訊息</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowCommands.cpp" line="374"/>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="269"/>
        <source>Decrypt and Verify Message</source>
        <translation>解密並驗證訊息</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowCommands.cpp" line="358"/>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="275"/>
        <source>Sign</source>
        <translation>簽章</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowCommands.cpp" line="328"/>
        <source>Crypto</source>
        <translation>密碼學</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowCommands.cpp" line="359"/>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="276"/>
        <source>Sign Message</source>
        <translation>簽章訊息</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowCommands.cpp" line="362"/>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="281"/>
        <source>Verify</source>
        <translation>驗證</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowCommands.cpp" line="363"/>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="282"/>
        <source>Verify Message</source>
        <translation>驗證訊息</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowCommands.cpp" line="379"/>
        <source>Encrypt and Encode</source>
        <translation>加密並編碼</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowCommands.cpp" line="380"/>
        <source>Encrypt the message, then encode it with a module&apos;s encoder</source>
        <translation>加密訊息，然後使用模組的編碼器進行編碼。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowCommands.cpp" line="395"/>
        <source>Message</source>
        <translation>訊息</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="288"/>
        <source>Sym. Encrypt</source>
        <translation>對稱加密</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="289"/>
        <source>Encrypt Message (Symmetric)</source>
        <translation>加密訊息（對稱）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="299"/>
        <source>New Keypair</source>
        <translation>新增金鑰對</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="300"/>
        <source>Generate KeyPair</source>
        <translation>產生金鑰對</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="308"/>
        <source>Quick Generate</source>
        <translation>快速產生</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="309"/>
        <source>Generate a key pair in one click, with the default profile and user ID pattern from Settings</source>
        <translation>一鍵產生金鑰對，使用設定中的預設設定檔與使用者 ID 模式</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="316"/>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="451"/>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="608"/>
        <source>File</source>
        <translation>檔案</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="318"/>
        <source>Import New Key From File</source>
        <translation>從檔案匯入新金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="324"/>
        <source>Clipboard</source>
        <translation>剪貼簿</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="326"/>
        <source>Import New Key From Clipboard</source>
        <translation>從剪貼簿匯入新金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="332"/>
        <source>Editor</source>
        <translation>編輯器</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="333"/>
        <source>Import New Key From Editor</source>
        <translation>從編輯器匯入新金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowCommands.cpp" line="387"/>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="338"/>
        <source>Manage Keys</source>
        <translation>管理金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowCommands.cpp" line="388"/>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="339"/>
        <source>Open Key Management</source>
        <translation>開啟金鑰管理</translation>
    </message>
    <message>
        <source>Clear Password Cache</source>
        <translation type="vanished">清除密碼快取</translation>
    </message>
    <message>
        <source>Clear Password Cache of GnuPG</source>
        <translation type="vanished">清除 GnuPG 的密碼快取</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="351"/>
        <source>Open Smart Card Controller</source>
        <translation>開啟智慧卡控制器</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="352"/>
        <source>Open Smart Card Controller Dialog</source>
        <translation>開啟智慧卡控制器對話框</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="376"/>
        <source>Show Application Log</source>
        <translation>顯示應用程式日誌</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="377"/>
        <source>Show the application log view</source>
        <translation>顯示應用程式日誌檢視</translation>
    </message>
    <message>
        <source>IM Encrypt</source>
        <translation type="vanished">IM 加密</translation>
    </message>
    <message>
        <source>Encrypt the current text into a compact, single-line format that is safe to paste into instant messengers. Recipients decrypt it with the normal Decrypt action.</source>
        <translation type="vanished">將目前文字加密為緊湊的單行格式，可安全貼上至即時通訊軟體。收件者可使用一般的解密動作來解密。</translation>
    </message>
    <message>
        <source>IM Encrypt &amp;&amp; Sign</source>
        <translation type="vanished">IM 加密 &amp;&amp; 簽署</translation>
    </message>
    <message>
        <source>Encrypt and sign the current text into a compact, single-line format that is safe to paste into instant messengers. Recipients decrypt and verify it with the normal Decrypt &amp; Verify action.</source>
        <translation type="vanished">將目前文字加密並簽署為緊湊的單行格式，可安全貼上至即時通訊軟體。收件者可使用一般的解密並&amp;驗證動作來解密及驗證。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowCommands.cpp" line="334"/>
        <location filename="../../../../src/ui/main_window/MainWindowCommands.cpp" line="393"/>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="453"/>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="616"/>
        <source>Open</source>
        <translation>開啟</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="458"/>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="623"/>
        <source>Workspace</source>
        <translation>工作區</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="536"/>
        <source>Profiles</source>
        <translation>設定檔</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="541"/>
        <source>Open Recent</source>
        <translation>開啟最近使用的檔案</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="560"/>
        <source>Advanced</source>
        <translation>進階</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="616"/>
        <source>Open a file or directory</source>
        <translation>開啟檔案或目錄</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="624"/>
        <source>Open a text editor or file panel</source>
        <translation>開啟文字編輯器或檔案面板</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="646"/>
        <source>Import</source>
        <translation>匯入</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="647"/>
        <source>Import a key from file, editor, or clipboard</source>
        <translation>從檔案、編輯器或剪貼簿匯入金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="672"/>
        <source>Text Tools</source>
        <translation>文字工具</translation>
    </message>
    <message>
        <source>Profile: %1  (temporary)</source>
        <translation type="vanished">設定檔：%1（暫時）</translation>
    </message>
    <message>
        <source>Profile: %1</source>
        <translation type="vanished">設定檔：%1</translation>
    </message>
    <message>
        <source>Opened from a file, and not kept on this computer. Closing asks whether to save the changes back into it.</source>
        <translation type="vanished">從檔案開啟，未保留在此電腦上。關閉時會詢問是否將變更儲存回檔案。</translation>
    </message>
    <message>
        <source>This window&apos;s profile — its own settings, keys and saved state</source>
        <translation type="vanished">此視窗的設定檔——其自身的設定、金鑰與已儲存狀態。</translation>
    </message>
    <message>
        <source>Current OpenPGP backend and version</source>
        <translation type="vanished">目前的 OpenPGP 後端與版本</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="819"/>
        <source>Status Panel</source>
        <translation>狀態面板</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowSlotUI.cpp" line="155"/>
        <source>Open Profile File</source>
        <translation>開啟設定檔檔案</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowSlotUI.cpp" line="192"/>
        <location filename="../../../../src/ui/main_window/MainWindowSlotUI.cpp" line="252"/>
        <source>Cannot Open Profile</source>
        <translation>無法開啟設定檔</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowSlotUI.cpp" line="230"/>
        <source>Nothing opened yet</source>
        <translation>尚未開啟任何內容</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowSlotUI.cpp" line="243"/>
        <source>%1  (open in another window)</source>
        <translation>%1（在另一個視窗中開啟）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowSlotUI.cpp" line="325"/>
        <location filename="../../../../src/ui/main_window/MainWindowSlotUI.cpp" line="344"/>
        <source>Cannot Export Profile</source>
        <translation>無法匯出設定檔</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowSlotUI.cpp" line="326"/>
        <source>The application key is not available, so the profile could not be packed.</source>
        <translation>應用程式金鑰不可用，因此無法打包設定檔。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowSlotUI.cpp" line="334"/>
        <source>Exporting Profile</source>
        <translation>正在匯出設定檔</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowSlotUI.cpp" line="353"/>
        <source>&quot;%1&quot; was saved as an encrypted backup.</source>
        <translation>&quot;%1&quot; 已儲存為加密備份。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowSlotUI.cpp" line="368"/>
        <source>Keep your passphrase safe. Without it, this file cannot be opened, and it cannot be recovered.</source>
        <translation>請妥善保管您的通關片語。沒有它，此檔案將無法開啟，也無法復原。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowSlotUI.cpp" line="372"/>
        <source>Show in Folder</source>
        <translation>在資料夾中顯示</translation>
    </message>
    <message>
        <source>&quot;%1&quot; was written to a single file.</source>
        <translation type="vanished">&quot;%1&quot; 已寫入單一檔案。</translation>
    </message>
    <message>
        <source>Left out</source>
        <translation type="vanished">遺漏</translation>
    </message>
    <message>
        <source>A profile file only carries the profile itself.</source>
        <translation type="vanished">設定檔僅包含設定檔本身。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowSlotUI.cpp" line="370"/>
        <source>Done</source>
        <translation>完成</translation>
    </message>
    <message>
        <source>These were not included, because a profile file only carries the profile itself: %1</source>
        <translation type="vanished">這些未包含在內，因為設定檔僅包含設定檔本身：%1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowSlotUI.cpp" line="352"/>
        <source>Profile Exported</source>
        <translation>設定檔已匯出</translation>
    </message>
    <message>
        <source>&quot;%1&quot; was written to:</source>
        <translation type="vanished">&quot;%1&quot; 已寫入至：</translation>
    </message>
    <message>
        <source>It can only be opened with the passphrase you chose. There is no way to recover it.</source>
        <translation type="vanished">只能使用您選擇的通關片語開啟。無法恢復。</translation>
    </message>
    <message>
        <source>It is not protected: anyone who gets this file can read the keys inside it.</source>
        <translation type="vanished">不受保護：任何取得此檔案的人都能讀取其中的金鑰。</translation>
    </message>
    <message>
        <source>Successful Operation</source>
        <translation type="vanished">操作成功</translation>
    </message>
    <message>
        <source>Clear password cache successfully</source>
        <translation type="vanished">成功清除密碼快取</translation>
    </message>
    <message>
        <source>Failed Operation</source>
        <translation type="vanished">操作失敗</translation>
    </message>
    <message>
        <source>Failed to clear password cache of GnuPG</source>
        <translation type="vanished">無法清除 GnuPG 的密碼快取</translation>
    </message>
    <message>
        <source>Engine: %1</source>
        <translation type="vanished">引擎：%1</translation>
    </message>
    <message>
        <source>Engine: %1 %2</source>
        <translation type="vanished">引擎：%1 %2</translation>
    </message>
    <message>
        <source>Reload All Components</source>
        <translation type="vanished">重新載入所有元件</translation>
    </message>
    <message>
        <source>Reload All GnuPG&apos;s Components</source>
        <translation type="vanished">重新載入所有 GnuPG 元件</translation>
    </message>
    <message>
        <source>Reload all the GnuPG&apos;s components successfully</source>
        <translation type="vanished">成功重新載入所有 GnuPG 元件</translation>
    </message>
    <message>
        <source>Failed to reload all or one of the GnuPG&apos;s component(s)</source>
        <translation type="vanished">無法重新載入全部或部分 GnuPG 元件</translation>
    </message>
    <message>
        <source>Restart All Components</source>
        <translation type="vanished">重新啟動所有元件</translation>
    </message>
    <message>
        <source>Restart All GnuPG&apos;s Components</source>
        <translation type="vanished">重新啟動所有 GnuPG 元件</translation>
    </message>
    <message>
        <source>Restart all the GnuPG&apos;s components successfully</source>
        <translation type="vanished">成功重新啟動所有 GnuPG 元件</translation>
    </message>
    <message>
        <source>Failed to restart all or one of the GnuPG&apos;s component(s)</source>
        <translation type="vanished">無法重新啟動全部或部分 GnuPG 元件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowCommands.cpp" line="332"/>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="60"/>
        <source>New Text Editor</source>
        <translation>新增文字編輯器</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="75"/>
        <source>New File Panel</source>
        <translation>新增檔案面板</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="81"/>
        <source>File...</source>
        <translation>檔案...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="82"/>
        <source>Open a file in the file panel</source>
        <translation>在檔案面板中開啟檔案</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="87"/>
        <source>Directory...</source>
        <translation>目錄...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="88"/>
        <source>Open a directory in the file panel</source>
        <translation>在檔案面板中開啟目錄</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowCommands.cpp" line="344"/>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="109"/>
        <source>Close Tab</source>
        <translation>關閉分頁</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowCommands.cpp" line="345"/>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="110"/>
        <source>Close the current tab</source>
        <translation>關閉目前分頁</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowCommands.cpp" line="367"/>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="254"/>
        <source>Encrypt &amp;&amp; Sign</source>
        <translation>加密 &amp;&amp; 簽章</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowCommands.cpp" line="373"/>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="268"/>
        <source>Decrypt &amp;&amp; Verify</source>
        <translation>解密 &amp;&amp; 驗證</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="345"/>
        <source>Open Module Controller</source>
        <translation>開啟模組控制器</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="346"/>
        <source>Open Module Controller Dialog</source>
        <translation>開啟模組控制器對話框</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="359"/>
        <source>About</source>
        <translation>關於</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="360"/>
        <source>Show the application&apos;s About box</source>
        <translation>顯示應用程式的「關於」視窗</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="370"/>
        <source>Open Wizard</source>
        <translation>開啟精靈</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="371"/>
        <source>Open the wizard</source>
        <translation>開啟精靈</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="382"/>
        <source>Append Public Key to Editor</source>
        <translation>將公開金鑰附加至編輯器</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="383"/>
        <source>Append selected Keypair&apos;s Public Key to Editor</source>
        <translation>將所選金鑰對的公開金鑰附加至編輯器</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="388"/>
        <source>Append Create DateTime to Editor</source>
        <translation>將建立日期時間附加至編輯器</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="389"/>
        <source>Append selected Key&apos;s creation date and time to Editor</source>
        <translation>將所選金鑰的建立日期與時間附加至編輯器</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="394"/>
        <source>Append Expire DateTime to Editor</source>
        <translation>將到期日期時間附加至編輯器</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="395"/>
        <source>Append selected Key&apos;s expiration date and time to Editor</source>
        <translation>將所選金鑰的到期日期與時間附加至編輯器</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="400"/>
        <source>Append Fingerprint to Editor</source>
        <translation>將指紋附加至編輯器</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="401"/>
        <source>Append selected Key&apos;s Fingerprint to Editor</source>
        <translation>將所選金鑰的指紋附加至編輯器</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="406"/>
        <source>Copy Email</source>
        <translation>複製電子郵件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="407"/>
        <source>Copy selected Keypair&apos;s to clipboard</source>
        <translation>將所選金鑰對複製到剪貼簿</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="412"/>
        <source>Copy Default UID</source>
        <translation>複製預設 UID</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="413"/>
        <source>Copy selected Keypair&apos;s default UID to clipboard</source>
        <translation>將所選金鑰對的預設 UID 複製到剪貼簿</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="418"/>
        <source>Copy Key ID</source>
        <translation>複製金鑰 ID</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="419"/>
        <source>Copy selected Keypair&apos;s ID to clipboard</source>
        <translation>將所選金鑰對的 ID 複製到剪貼簿</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="424"/>
        <source>Show Key Details</source>
        <translation>顯示金鑰詳細資訊</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="425"/>
        <source>Show Details for this Key</source>
        <translation>顯示此金鑰的詳細資訊</translation>
    </message>
    <message>
        <source>Add To Favourite</source>
        <translation type="vanished">加入至我的最愛</translation>
    </message>
    <message>
        <source>Add this key to Favourite Table</source>
        <translation type="vanished">將此金鑰加入至我的最愛列表</translation>
    </message>
    <message>
        <source>Remove From Favourite</source>
        <translation type="vanished">從我的最愛移除</translation>
    </message>
    <message>
        <source>Remove this key from Favourite Table</source>
        <translation type="vanished">從我的最愛列表中移除此金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="430"/>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="431"/>
        <source>Set Owner Trust Level</source>
        <translation>設定擁有者信任等級</translation>
    </message>
    <message>
        <source>Remove PGP Header</source>
        <translation type="vanished">移除 PGP 標頭</translation>
    </message>
    <message>
        <source>Add PGP Header</source>
        <translation type="vanished">加入 PGP 標頭</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="473"/>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="663"/>
        <source>Edit</source>
        <translation>編輯</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="504"/>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="638"/>
        <source>Keys</source>
        <translation>金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowCommands.cpp" line="385"/>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="507"/>
        <source>Import Key</source>
        <translation>匯入金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="577"/>
        <source>View</source>
        <translation>檢視</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="587"/>
        <source>Help</source>
        <translation>說明</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="491"/>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="633"/>
        <source>Operations</source>
        <translation>操作</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="61"/>
        <source>Open a new text editor</source>
        <translation>開啟新的文字編輯器</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="76"/>
        <source>Open a new file panel</source>
        <translation>開啟新的檔案面板</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="738"/>
        <source>Ready</source>
        <translation>就緒</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="742"/>
        <source>Key ToolBox</source>
        <translation>金鑰工具箱</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="767"/>
        <source>Default</source>
        <translation>預設</translation>
    </message>
    <message>
        <source>Favourite</source>
        <translation type="vanished">我的最愛</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="775"/>
        <source>Key Group</source>
        <translation>金鑰群組</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="782"/>
        <source>Only Public Key</source>
        <translation>僅公開金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="790"/>
        <source>Has Private Key</source>
        <translation>擁有私密金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="300"/>
        <source>More than one of the selected files would be written to the same place, so one result would replace another:

%1

Process them separately.</source>
        <translation>選取的檔案中有多個會寫入同一個位置，因此其中一個結果會取代另一個：

%1

請分別處理它們。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="310"/>
        <source>The folder &quot;%1&quot; already exists.

If the operation succeeds, it is replaced by the new folder, and the existing one is kept beside it as &quot;%2&quot;.
Do you want to continue?</source>
        <translation>資料夾 &quot;%1&quot; 已存在。

若操作成功，它會被新的資料夾取代，而現有的資料夾會保留在其旁，名為 &quot;%2&quot;。
您要繼續嗎？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="858"/>
        <location filename="../../../../src/ui/main_window/MainWindowSlotFunction.cpp" line="687"/>
        <source>The tab the text came from was closed, or no longer holds a text document.</source>
        <translation>文字來源的分頁已關閉，或已不再包含文字文件。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="1135"/>
        <source>Cannot read the data file &quot;%1&quot;: %2</source>
        <translation>無法讀取資料檔案 &quot;%1&quot;：%2</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="1137"/>
        <source>the path is not absolute</source>
        <translation>路徑不是絕對路徑</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowCommands.cpp" line="314"/>
        <source>From the module %1.</source>
        <translation>來自模組 %1。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="114"/>
        <source>Close All Tabs</source>
        <translation>關閉所有分頁</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="115"/>
        <source>Close every tab</source>
        <translation>關閉所有分頁</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="470"/>
        <source>Show Open Tabs...</source>
        <translation>顯示已開啟的分頁...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="471"/>
        <source>Search the open tabs and switch to one</source>
        <translation>搜尋已開啟的分頁並切換至其中一個</translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="1019"/>
        <source>Symmetric encryption of %n item(s) with one password</source>
        <translation>
            <numerusform>使用一個密碼對 %n 個項目進行對稱式加密</numerusform>
        </translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::MetaListPanel</name>
    <message>
        <location filename="../../../../src/ui/widgets/MetaListPanel.cpp" line="81"/>
        <source>These come from the file&apos;s unencrypted header, which anyone holding the file can change.</source>
        <translation>這些來自檔案未加密的標頭，任何持有該檔案的人都可以變更。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::ModuleCommandsPanel</name>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleDeveloperPanel.cpp" line="365"/>
        <source>Clear Log</source>
        <translation>清除日誌</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleDeveloperPanel.cpp" line="344"/>
        <source>Filter commands...</source>
        <translation>篩選命令...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleDeveloperPanel.cpp" line="353"/>
        <source>Arguments as one JSON object; empty for none. Blobs cannot be given here.</source>
        <translation>參數以單一 JSON 物件表示；若無參數則留空。此處不能提供 Blob。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleDeveloperPanel.cpp" line="357"/>
        <source>Invoke as Host</source>
        <translation>以主機身分叫用</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleDeveloperPanel.cpp" line="359"/>
        <source>Runs the command with the Host&apos;s own authority, which no module has: capability checks do not apply.</source>
        <translation>使用主機自身的權限執行命令，這是任何模組都沒有的權限：能力檢查不適用。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleDeveloperPanel.cpp" line="446"/>
        <source>Arguments refused, %1</source>
        <translation>參數遭拒絕，%1</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::ModuleControllerDialog</name>
    <message>
        <source>Module Information</source>
        <translation type="vanished">模組資訊</translation>
    </message>
    <message>
        <source>Actions</source>
        <translation type="vanished">動作</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="124"/>
        <source>Show Modules Folder</source>
        <translation>顯示模組目錄</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="92"/>
        <source>Registered Modules</source>
        <translation>已註冊模組</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="93"/>
        <source>Global Register Table</source>
        <translation>全域註冊表</translation>
    </message>
    <message>
        <source>Debugger</source>
        <translation type="vanished">除錯器</translation>
    </message>
    <message>
        <source>Tips: Module name front with &quot;*&quot; stands for integrated module.</source>
        <translation type="vanished">提示：模組名稱前帶有「*」者為整合模組。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="90"/>
        <source>Module Controller</source>
        <translation>模組控制器</translation>
    </message>
    <message>
        <source>Enable Auto Activate</source>
        <translation type="vanished">啟用自動啟動</translation>
    </message>
    <message>
        <source>BASIC INFO</source>
        <translation type="vanished">基本資訊</translation>
    </message>
    <message>
        <source>ID</source>
        <translation type="vanished">ID</translation>
    </message>
    <message>
        <source>Version</source>
        <translation type="vanished">版本</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="101"/>
        <source>Search modules...</source>
        <translation>搜尋模組...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="102"/>
        <source>All</source>
        <translation>全部</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="106"/>
        <source>Inactive</source>
        <translation>未啟用</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="108"/>
        <source>Integrated</source>
        <translation>整合</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="110"/>
        <source>External</source>
        <translation>外部</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="112"/>
        <source>Not Loaded</source>
        <translation>未載入</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="116"/>
        <source>Select a module to see its details.</source>
        <translation>選擇一個模組以查看其詳細資訊。</translation>
    </message>
    <message>
        <source>SDK Version</source>
        <translation type="vanished">SDK 版本</translation>
    </message>
    <message>
        <source>Qt ENV Version</source>
        <translation type="vanished">Qt 環境版本</translation>
    </message>
    <message>
        <source>Hash</source>
        <translation type="vanished">雜湊值</translation>
    </message>
    <message>
        <source>Path</source>
        <translation type="vanished">路徑</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="118"/>
        <source>Listening Events</source>
        <translation>監聽事件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="120"/>
        <source>Activate on Start</source>
        <translation>啟動時啟用</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="122"/>
        <source>Activate this module automatically when GpgFrontend starts.</source>
        <translation>當 GpgFrontend 啟動時自動啟用此模組。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="123"/>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="129"/>
        <source>Refresh</source>
        <translation>重新整理</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="126"/>
        <source>Search keys and values...</source>
        <translation>搜尋金鑰和數值...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="127"/>
        <source>Expand All</source>
        <translation>全部展開</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="128"/>
        <source>Collapse All</source>
        <translation>摺疊全部</translation>
    </message>
    <message>
        <source>Trigger Event</source>
        <translation type="vanished">觸發事件</translation>
    </message>
    <message>
        <source>Upsert GRT Value</source>
        <translation type="vanished">Upsert GRT 值</translation>
    </message>
    <message>
        <source>%1 modules · %2 active</source>
        <translation type="vanished">%1 個模組 · %2 個啟用中</translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="138"/>
        <source>%n module(s)</source>
        <translation>
            <numerusform>%n 個模組</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="140"/>
        <source>%n active</source>
        <translation>
            <numerusform>%n 個啟用中</numerusform>
        </translation>
    </message>
    <message>
        <source>Please provide an Event ID</source>
        <translation type="vanished">請提供事件 ID</translation>
    </message>
    <message>
        <source>Namespace</source>
        <translation type="vanished">命名空間</translation>
    </message>
    <message>
        <source>Key</source>
        <translation type="vanished">金鑰</translation>
    </message>
    <message>
        <source>Value</source>
        <translation type="vanished">值</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="214"/>
        <source>Modules are disabled. Change Module Discovery in Settings &gt; General to use them.</source>
        <translation>模組載入已停用。請在設定 &gt; 一般中啟用以使用模組。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="219"/>
        <source>Only integrated modules are loaded. To also load modules you have added, change Module Discovery in Settings &gt; General.</source>
        <translation>僅載入整合模組。若要從 mods 目錄載入外部模組，請在設定 &gt; 一般中變更模組載入政策。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="243"/>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="392"/>
        <source>Trust This Publisher Key...</source>
        <translation>信任此發布者金鑰...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="244"/>
        <source>Enable This Module</source>
        <translation>啟用此模組</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="263"/>
        <source>Trust This Publisher Key?</source>
        <translation>信任此發布者金鑰？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="264"/>
        <source>&lt;p&gt;Modules signed by this publisher key will be offered for you to enable, one at a time. Trusting it does not enable anything by itself.&lt;/p&gt;&lt;p&gt;&lt;b&gt;Publisher key fingerprint&lt;/b&gt;&lt;br/&gt;&lt;code&gt;%1&lt;/code&gt;&lt;/p&gt;&lt;p&gt;The key is the publisher&apos;s identity. Any name or website a module shows is only its own claim. A module signed with a different key will ask you again.&lt;/p&gt;&lt;p&gt;Only continue if you obtained this fingerprint from the module&apos;s author through a channel you trust.&lt;/p&gt;</source>
        <translation>&lt;p&gt;由此發行者金鑰簽署的模組會逐個提供給您啟用。信任此金鑰本身不會啟用任何模組。&lt;/p&gt;&lt;p&gt;&lt;b&gt;發行者金鑰指紋&lt;/b&gt;&lt;br/&gt;&lt;code&gt;%1&lt;/code&gt;&lt;/p&gt;&lt;p&gt;此金鑰為發行者的身分。模組顯示的任何名稱或網站都只是其自身的宣稱。以不同金鑰簽署的模組會再次要求您確認。&lt;/p&gt;&lt;p&gt;只有在您經由信任的管道從模組作者處取得此指紋時，才繼續進行。&lt;/p&gt;</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="277"/>
        <source>&lt;p&gt;A module you enable runs inside GpgFrontend and can do anything GpgFrontend can. The capabilities it lists are what it asked for, not a limit.&lt;/p&gt;</source>
        <translation>&lt;p&gt;您啟用的模組會在 GpgFrontend 內執行，可以做 GpgFrontend 能做的任何事。它列出的權限是它所請求的，並非限制。&lt;/p&gt;</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="285"/>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="302"/>
        <source>Not Saved</source>
        <translation>未儲存</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="286"/>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="303"/>
        <source>That decision could not be saved, so nothing has changed.</source>
        <translation>無法儲存該決定，因此沒有任何變更。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="311"/>
        <source>Enabled</source>
        <translation>已啟用</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="312"/>
        <source>This module will be loaded the next time GpgFrontend starts.</source>
        <translation>此模組將在下次 GpgFrontend 啟動時載入。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="346"/>
        <source>Needs Approval</source>
        <translation>需要核准</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="346"/>
        <source>Refused</source>
        <translation>已拒絕</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="354"/>
        <source>Status</source>
        <translation>狀態</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="355"/>
        <source>Waiting for you</source>
        <translation>等待您</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="356"/>
        <source>Not loaded</source>
        <translation>未載入</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="359"/>
        <source>Identifier</source>
        <translation>識別碼</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="361"/>
        <source>Descriptor</source>
        <translation>描述符</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="369"/>
        <source>Publisher key</source>
        <translation>發布者金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="371"/>
        <source>You have trusted this publisher key.</source>
        <translation>您已信任此發布者金鑰。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="372"/>
        <source>You have not trusted this publisher key. Before trusting it, compare its fingerprint with the one the publisher published.</source>
        <translation>您尚未信任此發布者金鑰。在信任之前，請將其指紋與發布者公布的指紋進行比對。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="391"/>
        <source>Publisher Key Trusted</source>
        <translation>已信任發布者金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="445"/>
        <source>● Active</source>
        <translation>● 啟用中</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="445"/>
        <source>○ Inactive</source>
        <translation>○ 未啟用</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="449"/>
        <source>Auto Start</source>
        <translation>自動啟動</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="454"/>
        <source>by %1</source>
        <translation>由 %1</translation>
    </message>
    <message>
        <source>N/A</source>
        <translation type="vanished">不適用</translation>
    </message>
    <message>
        <source>N/A (integrated)</source>
        <translation type="vanished">不適用（內建）</translation>
    </message>
    <message>
        <source>Click to open the containing folder</source>
        <translation type="vanished">按一下以開啟所在資料夾</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="472"/>
        <source>Listening Events (%1)</source>
        <translation>監聽事件（%1）</translation>
    </message>
    <message>
        <source>Auto Activate</source>
        <translation type="vanished">自動啟動</translation>
    </message>
    <message>
        <source>True</source>
        <translation type="vanished">是</translation>
    </message>
    <message>
        <source>False</source>
        <translation type="vanished">否</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="104"/>
        <source>Active</source>
        <translation>已啟用</translation>
    </message>
    <message>
        <source>METADATA</source>
        <translation type="vanished">中繼資料</translation>
    </message>
    <message>
        <source>Listening Event</source>
        <translation type="vanished">監聽事件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="474"/>
        <source>Deactivate</source>
        <translation>停用</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="475"/>
        <source>Activate</source>
        <translation>啟用</translation>
    </message>
    <message>
        <source>Disable Auto Activate</source>
        <translation type="vanished">停用自動啟動</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="95"/>
        <source>Events</source>
        <translation>事件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="99"/>
        <source>Commands</source>
        <translation>命令</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="97"/>
        <source>Module Status</source>
        <translation>模組狀態</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::ModuleEventsPanel</name>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleDeveloperPanel.cpp" line="189"/>
        <source>One key=value per line</source>
        <translation>每行一個 key=value</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleDeveloperPanel.cpp" line="192"/>
        <source>Fire</source>
        <translation>觸發</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleDeveloperPanel.cpp" line="196"/>
        <source>Clear Log</source>
        <translation>清除日誌</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleDeveloperPanel.cpp" line="199"/>
        <source>Event</source>
        <translation>事件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleDeveloperPanel.cpp" line="201"/>
        <source>Listeners</source>
        <translation>監聽器</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleDeveloperPanel.cpp" line="202"/>
        <source>Parameters</source>
        <translation>參數</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleDeveloperPanel.cpp" line="235"/>
        <source>Not an event this build fires.</source>
        <translation>此版本不會觸發此事件。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleDeveloperPanel.cpp" line="247"/>
        <source>No active module listens to it.</source>
        <translation>沒有作用中的模組監聽此事件。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleDeveloperPanel.cpp" line="256"/>
        <source>Parameters refused, %1</source>
        <translation>參數被拒絕：%1</translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/dialog/controller/ModuleDeveloperPanel.cpp" line="261"/>
        <source>Fired %1 to %n listener(s)</source>
        <translation>
            <numerusform>已向 %n 個監聽器觸發 %1</numerusform>
        </translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::ModuleItemDelegate</name>
    <message>
        <location filename="../../../../src/ui/widgets/ModuleListView.cpp" line="168"/>
        <source>Needs Approval</source>
        <translation>需要核准</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/ModuleListView.cpp" line="168"/>
        <source>Refused</source>
        <translation>已拒絕</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/ModuleListView.cpp" line="181"/>
        <source>Integrated</source>
        <translation>內建</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/ModuleListView.cpp" line="181"/>
        <source>External</source>
        <translation>外部</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/ModuleListView.cpp" line="196"/>
        <source>Signed</source>
        <translation>已簽署</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/ModuleListView.cpp" line="196"/>
        <source>Unsigned</source>
        <translation>未簽署</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/ModuleListView.cpp" line="203"/>
        <source>Auto</source>
        <translation>自動</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::ModuleStatusPanel</name>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleDeveloperPanel.cpp" line="284"/>
        <source>Commands</source>
        <translation>命令</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleDeveloperPanel.cpp" line="283"/>
        <source>Module</source>
        <translation>模組</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleDeveloperPanel.cpp" line="283"/>
        <source>State</source>
        <translation>狀態</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleDeveloperPanel.cpp" line="283"/>
        <source>Origin</source>
        <translation>來源</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleDeveloperPanel.cpp" line="283"/>
        <source>Entry Gate</source>
        <translation>入口閘道</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleDeveloperPanel.cpp" line="284"/>
        <source>Listening</source>
        <translation>監聽中</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleDeveloperPanel.cpp" line="284"/>
        <source>Answers Owed</source>
        <translation>待回覆</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleDeveloperPanel.cpp" line="284"/>
        <source>Calls</source>
        <translation>調用</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleDeveloperPanel.cpp" line="285"/>
        <source>Widgets</source>
        <translation>小工具</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleDeveloperPanel.cpp" line="291"/>
        <source>Refresh</source>
        <translation>重新整理</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleDeveloperPanel.cpp" line="294"/>
        <source>Read-only. Activate and deactivate on the first tab.</source>
        <translation>唯讀。可從第一個索引標籤啟用和停用。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleDeveloperPanel.cpp" line="326"/>
        <source>Integrated</source>
        <translation>內建</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleDeveloperPanel.cpp" line="326"/>
        <source>External</source>
        <translation>外部</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleDeveloperPanel.cpp" line="328"/>
        <source>Closed</source>
        <translation>已關閉</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleDeveloperPanel.cpp" line="328"/>
        <source>Open</source>
        <translation>已開啟</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::MoveKeyToCardPicker</name>
    <message>
        <location filename="../../../../src/ui/dialog/MoveKeyToCardPicker.cpp" line="126"/>
        <source>Select Key to Move to Card</source>
        <translation>選取要移至智慧卡的金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/MoveKeyToCardPicker.cpp" line="131"/>
        <source>Choose a Key or Subkey to Move</source>
        <translation>選擇要移動的金鑰或子金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/MoveKeyToCardPicker.cpp" line="137"/>
        <source>Select the single private key or subkey to move onto the smart card. Expand a key to choose a particular subkey. Only parts that can be stored on a card are selectable.</source>
        <translation>選擇要移至智慧卡的單一私鑰或子金鑰。展開金鑰以選取特定子金鑰。僅可選取能儲存於智慧卡的部分。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/MoveKeyToCardPicker.cpp" line="151"/>
        <source>Database</source>
        <translation>資料庫</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/MoveKeyToCardPicker.cpp" line="188"/>
        <source>Confirm</source>
        <translation>確認</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/MoveKeyToCardPicker.cpp" line="191"/>
        <source>Cancel</source>
        <translation>取消</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/MoveKeyToCardPicker.cpp" line="196"/>
        <source>Select One Key</source>
        <translation>選取一個金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/MoveKeyToCardPicker.cpp" line="197"/>
        <source>Please select exactly one key or subkey to move to the card.</source>
        <translation>請確切選取一個金鑰或子金鑰以移至智慧卡。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::NetworkTab</name>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsNetwork.cpp" line="66"/>
        <source>Proxy</source>
        <translation>代理伺服器</translation>
    </message>
    <message>
        <source>Network Ability</source>
        <translation type="vanished">網路功能</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsNetwork.cpp" line="67"/>
        <source>Operations</source>
        <translation>操作</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsNetwork.cpp" line="69"/>
        <source>Enable Proxy</source>
        <translation>啟用代理伺服器</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsNetwork.cpp" line="70"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsNetwork.cpp" line="73"/>
        <source>Port</source>
        <translation>連接埠</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsNetwork.cpp" line="72"/>
        <source>Host Address</source>
        <translation>主機位址</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsNetwork.cpp" line="74"/>
        <source>Proxy Type</source>
        <translation>代理類型</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsNetwork.cpp" line="75"/>
        <source>Username</source>
        <translation>使用者名稱</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsNetwork.cpp" line="76"/>
        <source>Password</source>
        <translation>密碼</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsNetwork.cpp" line="79"/>
        <source>Apply Proxy Settings and Check Proxy Connection</source>
        <translation>套用代理設定並檢查連線</translation>
    </message>
    <message>
        <source>Automatically fetch key publish status from key server.</source>
        <translation type="vanished">自動從金鑰伺服器獲取金鑰發布狀態。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsNetwork.cpp" line="133"/>
        <source>Test Server Url Accessibility</source>
        <translation>測試伺服器網址連線狀態</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsNetwork.cpp" line="134"/>
        <source>Server Url</source>
        <translation>伺服器網址</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsNetwork.cpp" line="144"/>
        <source>Success</source>
        <translation>成功</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsNetwork.cpp" line="145"/>
        <source>Successfully connect to the target server through the proxy server.</source>
        <translation>已成功透過代理伺服器連線至目標伺服器。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsNetwork.cpp" line="149"/>
        <source>Failed</source>
        <translation>失敗</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsNetwork.cpp" line="150"/>
        <source>Unable to connect to the target server through the proxy server. Proxy settings may be invalid.</source>
        <translation>無法透過代理伺服器連線至目標伺服器。代理設定可能無效。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsNetwork.cpp" line="160"/>
        <source>Test Proxy Server Connection...</source>
        <translation>測試代理伺服器連線...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsNetwork.cpp" line="161"/>
        <source>Is using your proxy settings to access the url. Note that this test operation will apply your proxy settings to the entire software.</source>
        <translation>正在使用您的代理設定來存取該網址。請注意，此測試操作會將您的代理設定套用至整個軟體。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::OpenTabsPopup</name>
    <message>
        <location filename="../../../../src/ui/widgets/OpenTabsPopup.cpp" line="170"/>
        <source>Search open tabs</source>
        <translation>搜尋已開啟的分頁</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/OpenTabsPopup.cpp" line="183"/>
        <source>No open tabs match</source>
        <translation>沒有符合的已開啟分頁</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::PassphraseDialog</name>
    <message>
        <location filename="../../../../src/ui/dialog/PassphraseDialog.cpp" line="39"/>
        <source>Passphrase Required</source>
        <translation>需要通行片語</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/PassphraseDialog.cpp" line="48"/>
        <source>Enter Passphrase</source>
        <translation>輸入通行片語</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/PassphraseDialog.cpp" line="55"/>
        <source>Please enter the passphrase required for the current operation.</source>
        <translation>請輸入目前操作所需的通行片語。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/PassphraseDialog.cpp" line="90"/>
        <source>Passphrase info: %1</source>
        <translation>通行片語資訊：%1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/PassphraseDialog.cpp" line="277"/>
        <source>Empty Passphrase</source>
        <translation>通行片語為空</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/PassphraseDialog.cpp" line="278"/>
        <source>Passphrase cannot be empty. Please enter a valid passphrase.</source>
        <translation>通行片語不能為空。請輸入有效的通行片語。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/PassphraseDialog.cpp" line="287"/>
        <source>Passphrase Mismatch</source>
        <translation>通行片語不符</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/PassphraseDialog.cpp" line="288"/>
        <source>The two passphrases do not match. Please enter them again.</source>
        <translation>兩次輸入的通行片語不符。請重新輸入。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/PassphraseDialog.cpp" line="117"/>
        <source>Enter your passphrase here</source>
        <translation>在此輸入您的通行片語</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/PassphraseDialog.cpp" line="64"/>
        <source>Incorrect Passphrase</source>
        <translation>通關片語錯誤</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/PassphraseDialog.cpp" line="67"/>
        <source>The passphrase you entered was incorrect. Please try again.</source>
        <translation>您輸入的通關片語不正確。請再試一次。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/PassphraseDialog.cpp" line="94"/>
        <source>This passphrase will be used to set a new password.</source>
        <translation>此通行片語將用於設定新密碼。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/PassphraseDialog.cpp" line="99"/>
        <source>Key ID: %1</source>
        <translation>金鑰 ID：%1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/PassphraseDialog.cpp" line="100"/>
        <source>Key UID: %1</source>
        <translation>金鑰 UID：%1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/PassphraseDialog.cpp" line="124"/>
        <source>Enter your passphrase again</source>
        <translation>再次輸入您的通行片語</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/PassphraseDialog.cpp" line="134"/>
        <source>Show</source>
        <translation>顯示</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/PassphraseDialog.cpp" line="154"/>
        <source>Passphrase:</source>
        <translation>通行片語：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/PassphraseDialog.cpp" line="174"/>
        <source>Strength:</source>
        <translation>強度：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/PassphraseDialog.cpp" line="182"/>
        <source>Confirm:</source>
        <translation>確認：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/PassphraseDialog.cpp" line="195"/>
        <source>OK</source>
        <translation>確定</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/PassphraseDialog.cpp" line="317"/>
        <source>Closing in %1:%2</source>
        <translation>將在 %1:%2 後關閉</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/PassphraseDialog.cpp" line="194"/>
        <source>Cancel</source>
        <translation>取消</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::PlainTextEditorPage</name>
    <message>
        <location filename="../../../../src/ui/widgets/PlainTextEditorPage.cpp" line="145"/>
        <source>Number of characters in the editor.</source>
        <translation>編輯器中的字元數。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/PlainTextEditorPage.cpp" line="147"/>
        <location filename="../../../../src/ui/widgets/PlainTextEditorPage.cpp" line="238"/>
        <source>LF</source>
        <translation>LF</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/PlainTextEditorPage.cpp" line="148"/>
        <source>Line ending style.</source>
        <translation>換行樣式。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/PlainTextEditorPage.cpp" line="152"/>
        <source>Text encoding.</source>
        <translation>文字編碼。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/PlainTextEditorPage.cpp" line="161"/>
        <source>SHA-256 checksum of editor content.</source>
        <translation>編輯器內容的 SHA-256 檢查碼。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/PlainTextEditorPage.cpp" line="232"/>
        <source>Ln %1, Col %2 · %3 chars%4</source>
        <translation>第 %1 行，第 %2 欄 · %3 個字元%4</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/PlainTextEditorPage.cpp" line="238"/>
        <source>CRLF</source>
        <translation>CRLF</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/PlainTextEditorPage.cpp" line="244"/>
        <source>The document has unsaved changes.</source>
        <translation>文件有未儲存的變更。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/PlainTextEditorPage.cpp" line="245"/>
        <source>The document is unchanged.</source>
        <translation>文件未變更。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/PlainTextEditorPage.cpp" line="533"/>
        <source>Loading... %1 KB</source>
        <translation>載入中... %1 KB</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/PlainTextEditorPage.cpp" line="895"/>
        <source>Message</source>
        <translation>訊息</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/PlainTextEditorPage.cpp" line="896"/>
        <source>Raw Source</source>
        <translation>原始來源</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/PlainTextEditorPage.cpp" line="975"/>
        <source>Protected Document</source>
        <translation>受保護文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/PlainTextEditorPage.cpp" line="1001"/>
        <source>Stop Editing</source>
        <translation>停止編輯</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/PlainTextEditorPage.cpp" line="1002"/>
        <source>Edit Raw Source</source>
        <translation>編輯原始來源</translation>
    </message>
    <message>
        <source>You are editing the raw source. What you type here is the document.</source>
        <translation type="vanished">您正在編輯原始來源。您在此輸入的內容即為文件。</translation>
    </message>
    <message>
        <source>Read-only. Unlock to edit the source.</source>
        <translation type="vanished">唯讀。解鎖以編輯原始來源。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/PlainTextEditorPage.cpp" line="1060"/>
        <source>Text Direction</source>
        <translation>文字方向</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/PlainTextEditorPage.cpp" line="1067"/>
        <source>Automatic</source>
        <translation>自動</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/PlainTextEditorPage.cpp" line="1068"/>
        <source>Left-to-Right</source>
        <translation>從左到右</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/PlainTextEditorPage.cpp" line="1069"/>
        <source>Right-to-Left</source>
        <translation>從右到左</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/PlainTextEditorPage.cpp" line="1083"/>
        <source>Which way the text runs. Automatic gives every line the direction of its own first letter.</source>
        <translation>文字排列的方向。自動模式會讓每一行依照其第一個字元的方向。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/PlainTextEditorPage.cpp" line="94"/>
        <location filename="../../../../src/ui/widgets/PlainTextEditorPage.cpp" line="142"/>
        <location filename="../../../../src/ui/widgets/PlainTextEditorPage.cpp" line="210"/>
        <location filename="../../../../src/ui/widgets/PlainTextEditorPage.cpp" line="447"/>
        <source>Loading...</source>
        <translation>載入中...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/PlainTextEditorPage.cpp" line="144"/>
        <source>Ln 1, Col 1 · 0 chars</source>
        <translation>第 1 行，第 1 欄 · 0 個字元</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/PlainTextEditorPage.cpp" line="151"/>
        <location filename="../../../../src/ui/widgets/PlainTextEditorPage.cpp" line="239"/>
        <source>UTF-8</source>
        <translation>UTF-8</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::ProfileCreateDialog</name>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileCreateDialog.cpp" line="64"/>
        <source>New Profile</source>
        <translation>新增設定檔</translation>
    </message>
    <message>
        <source>Its own keys and settings, opened in a window of its own.</source>
        <translation type="vanished">擁有自己的金鑰與設定，並在獨立視窗中開啟。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileCreateDialog.cpp" line="62"/>
        <source>Create Profile</source>
        <translation>建立設定檔</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileCreateDialog.cpp" line="94"/>
        <source>Give the new profile a name. It is shown in the profile list and the status bar, and you can change it later.</source>
        <translation>為新設定檔命名。名稱會顯示於設定檔清單與狀態列，之後可以變更。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileCreateDialog.cpp" line="99"/>
        <source>for example: Work</source>
        <translation>例如：工作</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileCreateDialog.cpp" line="110"/>
        <source>Choose where this profile&apos;s built-in key database lives.</source>
        <translation>選擇此設定檔內建金鑰資料庫的存放位置。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileCreateDialog.cpp" line="144"/>
        <source>You can add more key databases later in Settings, under Key Databases.</source>
        <translation>您之後可以在「設定」中的「金鑰資料庫」新增更多金鑰資料庫。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileCreateDialog.cpp" line="155"/>
        <source>Choose which of this window&apos;s settings the new profile starts with.</source>
        <translation>選擇新設定檔要沿用此視窗的哪些設定作為起始設定。</translation>
    </message>
    <message>
        <source>Shown in the profile list and the status bar. You can change it later.</source>
        <translation type="vanished">顯示於設定檔清單與狀態列。您之後可以變更。</translation>
    </message>
    <message>
        <source>Name</source>
        <translation type="vanished">名稱</translation>
    </message>
    <message>
        <source>Keys live inside this profile and can be exported with it as one file.</source>
        <translation type="vanished">金鑰位於此設定檔中，可隨設定檔匯出為單一檔案。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileCreateDialog.cpp" line="124"/>
        <source>Recommended</source>
        <translation>建議</translation>
    </message>
    <message>
        <source>Your existing keys, shared with the system. Not carried in a profile file.</source>
        <translation type="vanished">您現有的金鑰，與系統共用。不會放入設定檔檔案中攜帶。</translation>
    </message>
    <message>
        <source>Keys</source>
        <translation type="vanished">金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileCreateDialog.cpp" line="162"/>
        <source>Start with this window&apos;s settings</source>
        <translation>沿用此視窗的設定開始</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileCreateDialog.cpp" line="224"/>
        <source>Never copied: keys, key databases, the workspace folder, key protection and proxy credentials.</source>
        <translation>絕不複製：金鑰、金鑰資料庫、工作區資料夾、金鑰保護與代理伺服器認證資訊。</translation>
    </message>
    <message>
        <source>Settings</source>
        <translation type="vanished">設定</translation>
    </message>
    <message>
        <source>Start with an empty keyring</source>
        <translation type="vanished">以空白金鑰環開始</translation>
    </message>
    <message>
        <source>Keys live inside this profile. It stays separate from everything else and can be exported as a single file. It opens with no keys, so you will import or create them here.</source>
        <translation type="vanished">金鑰位於此設定檔中。此設定檔與其他項目完全分離，可匯出為單一檔案。一開始沒有金鑰，因此您將在此匯入或建立金鑰。</translation>
    </message>
    <message>
        <source>Use the system GnuPG keyring</source>
        <translation type="vanished">使用系統 GnuPG 金鑰環</translation>
    </message>
    <message>
        <source>The same keys you already have. They are shared with the rest of the system, so they are not really separate and cannot be carried inside a profile file.</source>
        <translation type="vanished">也就是您已擁有的金鑰。它們與系統其他部分共用，因此並非真正獨立，也無法放入設定檔檔案中攜帶。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::ProfileExportDialog</name>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileExportDialog.cpp" line="55"/>
        <source>Export backup</source>
        <translation>匯出備份</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileExportDialog.cpp" line="64"/>
        <location filename="../../../../src/ui/dialog/profile/ProfileExportDialog.cpp" line="286"/>
        <source>Export Profile</source>
        <translation>匯出設定檔</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileExportDialog.cpp" line="95"/>
        <source>Check what the backup file will contain.</source>
        <translation>確認備份檔案將包含的內容。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileExportDialog.cpp" line="132"/>
        <source>Choose a passphrase to encrypt the backup. It cannot be recovered, so keep it somewhere safe.</source>
        <translation>選擇通關片語以加密備份。此通關片語無法復原，請妥善保管。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileExportDialog.cpp" line="189"/>
        <source>Check the summary, then choose where to save the file.</source>
        <translation>確認摘要，然後選擇檔案的儲存位置。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileExportDialog.cpp" line="205"/>
        <source>No location chosen yet</source>
        <translation>尚未選擇位置</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileExportDialog.cpp" line="213"/>
        <source>Choose where to save the file</source>
        <translation>選擇檔案的儲存位置</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileExportDialog.cpp" line="217"/>
        <source>Browse...</source>
        <translation>瀏覽...</translation>
    </message>
    <message>
        <source>&quot;%1&quot; is written into a single file you can copy to another computer and import there.</source>
        <translation type="vanished">「%1」會寫入到一個單一檔案中，您可以將其複製到另一台電腦後在那裡匯入。</translation>
    </message>
    <message>
        <source>— choose a file —</source>
        <translation type="vanished">— 選擇檔案 —</translation>
    </message>
    <message>
        <source>No file chosen yet.</source>
        <translation type="vanished">尚未選擇檔案。</translation>
    </message>
    <message>
        <source>Choose...</source>
        <translation type="vanished">選擇...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileExportDialog.cpp" line="200"/>
        <source>Save to</source>
        <translation>儲存至</translation>
    </message>
    <message>
        <source>The file cannot be opened without this passphrase, and it cannot be recovered.</source>
        <translation type="vanished">沒有此通關片語，就無法開啟此檔案，且無法復原。</translation>
    </message>
    <message>
        <source>Export &quot;%1&quot;</source>
        <translation type="vanished">匯出 &quot;%1&quot;</translation>
    </message>
    <message>
        <source>Everything below is written into a single file you can copy to another computer and import there.</source>
        <translation type="vanished">以下所有內容會寫入到一個單一檔案，您可以複製到另一台電腦後在那裡匯入。</translation>
    </message>
    <message>
        <source>Total</source>
        <translation type="vanished">總計</translation>
    </message>
    <message>
        <source>What goes in</source>
        <translation type="vanished">內容包含</translation>
    </message>
    <message>
        <source>The file cannot be opened without this passphrase, and there is no way to recover it. This computer&apos;s keychain is not used: the file has to open on another computer.</source>
        <translation type="vanished">沒有此通關片語就無法開啟檔案，且無法復原。此電腦的鑰匙圈不會被使用：檔案必須在另一台電腦上開啟。</translation>
    </message>
    <message>
        <source>XChaCha20-Poly1305, with a key derived from your passphrase using Argon2id.</source>
        <translation type="vanished">XChaCha20-Poly1305，以您的通關片語透過 Argon2id 衍生金鑰。</translation>
    </message>
    <message>
        <source>%1 free</source>
        <translation type="vanished">%1 可用</translation>
    </message>
    <message>
        <source>Choose where to save the file to continue.</source>
        <translation type="vanished">選擇儲存檔案的位置以繼續。</translation>
    </message>
    <message>
        <source>Include my workspace files (%1)</source>
        <translation type="vanished">包含我的工作區檔案 (%1)</translation>
    </message>
    <message>
        <source>Protection</source>
        <translation type="vanished">保護</translation>
    </message>
    <message>
        <source>Protect with a passphrase</source>
        <translation type="vanished">使用通關片語保護</translation>
    </message>
    <message>
        <source>Passphrase</source>
        <translation type="vanished">通關片語</translation>
    </message>
    <message>
        <source>Repeat</source>
        <translation type="vanished">重複</translation>
    </message>
    <message>
        <source>No protection</source>
        <translation type="vanished">無防護</translation>
    </message>
    <message>
        <source>Export</source>
        <translation type="vanished">匯出</translation>
    </message>
    <message>
        <source>Settings</source>
        <translation type="vanished">設定</translation>
    </message>
    <message>
        <source>Saved state, key groups and categories</source>
        <translation type="vanished">已儲存的狀態、金鑰群組與分類</translation>
    </message>
    <message>
        <source>Keys stored inside this profile</source>
        <translation type="vanished">儲存在此設定檔內的金鑰</translation>
    </message>
    <message>
        <source>Logs and modules are never included. Keys kept outside this profile, such as the system GnuPG keyring, stay where they are.</source>
        <translation type="vanished">日誌與模組絕不會被包含在內。保留在此設定檔外的金鑰（例如系統 GnuPG 金鑰環）會維持在原處。</translation>
    </message>
    <message>
        <source>The file cannot be opened without this passphrase, and there is no way to recover it. Keys wrapped by this computer&apos;s keychain are not used: the file has to open on another computer.</source>
        <translation type="vanished">若無此通關片語，檔案將無法開啟，且無法復原。由本機鑰匙圈包裝的金鑰不會被使用：檔案必須在另一台電腦上開啟。</translation>
    </message>
    <message>
        <source>The two entries do not match.</source>
        <translation type="vanished">兩個輸入項目不符。</translation>
    </message>
    <message>
        <source>Anyone who gets this file can read your keys and everything in the profile, and can change it before you import it.</source>
        <translation type="vanished">任何人取得此檔案，都能讀取您的金鑰及設定檔中的所有內容，並可在您匯入前加以修改。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::ProfileManagerDialog</name>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileManagerDialog.cpp" line="90"/>
        <location filename="../../../../src/ui/dialog/profile/ProfileManagerDialog.cpp" line="107"/>
        <source>Profiles On This Computer</source>
        <translation>此電腦上的設定檔</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileManagerDialog.cpp" line="108"/>
        <source>The profiles kept on this computer. Each one has its own settings, keys and saved state. Opening one starts a new window; this window stays exactly as it is.</source>
        <translation>儲存在此電腦上的設定檔。每個設定檔都有自己的設定、金鑰和儲存狀態。開啟一個設定檔會啟動新視窗；此視窗保持不變。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileManagerDialog.cpp" line="116"/>
        <source>Name</source>
        <translation>名稱</translation>
    </message>
    <message>
        <source>Folder</source>
        <translation type="vanished">資料夾</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileManagerDialog.cpp" line="116"/>
        <source>Type</source>
        <translation>類型</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileManagerDialog.cpp" line="116"/>
        <source>Last Opened</source>
        <translation>上次開啟</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileManagerDialog.cpp" line="116"/>
        <source>Status</source>
        <translation>狀態</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileManagerDialog.cpp" line="139"/>
        <location filename="../../../../src/ui/dialog/profile/ProfileManagerDialog.cpp" line="186"/>
        <source>Open</source>
        <translation>開啟</translation>
    </message>
    <message>
        <source>New...</source>
        <translation type="vanished">新增...</translation>
    </message>
    <message>
        <source>New Temporary</source>
        <translation type="vanished">新增臨時</translation>
    </message>
    <message>
        <source>Import...</source>
        <translation type="vanished">匯入...</translation>
    </message>
    <message>
        <source>Delete</source>
        <translation type="vanished">刪除</translation>
    </message>
    <message>
        <source>Open Folder</source>
        <translation type="vanished">開啟資料夾</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileManagerDialog.cpp" line="140"/>
        <source>Open the selected profile in a new window</source>
        <translation>在一個新視窗中開啟選取的設定檔</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileManagerDialog.cpp" line="141"/>
        <source>Show in Folder</source>
        <translation>在資料夾中顯示</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileManagerDialog.cpp" line="144"/>
        <source>Delete...</source>
        <translation>刪除...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileManagerDialog.cpp" line="162"/>
        <source>New Profile...</source>
        <translation>新增設定檔...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileManagerDialog.cpp" line="163"/>
        <source>Start an empty profile on this computer</source>
        <translation>在此電腦上啟動一個空白設定檔</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileManagerDialog.cpp" line="164"/>
        <source>New Temporary Profile</source>
        <translation>新增臨時設定檔</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileManagerDialog.cpp" line="166"/>
        <source>Start an empty, throwaway profile in a new window. Everything in it is destroyed when that window closes.</source>
        <translation>在新視窗中啟動一個空白、用完即丟的設定檔。該視窗關閉時，其中的所有內容都會被銷毀。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileManagerDialog.cpp" line="169"/>
        <source>Import Profile File...</source>
        <translation>匯入設定檔檔案...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileManagerDialog.cpp" line="174"/>
        <source>Copy a profile file into a new profile kept on this computer. The file is not used again afterwards.</source>
        <translation>將設定檔檔案複製到在此電腦上保留的新設定檔。之後不再使用該檔案。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileManagerDialog.cpp" line="146"/>
        <source>Remove the selected profile and everything in it, permanently</source>
        <translation>永久移除選取的設定檔及其所有內容</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileManagerDialog.cpp" line="143"/>
        <source>Show the selected profile&apos;s folder in the file manager</source>
        <translation>在檔案管理員中顯示選取的設定檔的資料夾</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileManagerDialog.cpp" line="177"/>
        <source>New</source>
        <translation>新增</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileManagerDialog.cpp" line="183"/>
        <source>More actions for the selected profile</source>
        <translation>所選設定檔的更多動作</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileManagerDialog.cpp" line="189"/>
        <source>Close</source>
        <translation>關閉</translation>
    </message>
    <message>
        <source>%1  (open)</source>
        <translation type="vanished">%1  (開啟)</translation>
    </message>
    <message>
        <source>This window</source>
        <translation type="vanished">此視窗</translation>
    </message>
    <message>
        <source>Not created yet</source>
        <translation type="vanished">尚未建立</translation>
    </message>
    <message>
        <source>Open in another window</source>
        <translation type="vanished">在另一個視窗中開啟</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileManagerDialog.cpp" line="324"/>
        <source>Cannot Open Profile</source>
        <translation>無法開啟設定檔</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileManagerDialog.cpp" line="340"/>
        <location filename="../../../../src/ui/dialog/profile/ProfileManagerDialog.cpp" line="349"/>
        <source>Delete Profile</source>
        <translation>刪除設定檔</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileManagerDialog.cpp" line="341"/>
        <source>Delete &quot;%1&quot;?</source>
        <translation>刪除「%1」？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileManagerDialog.cpp" line="342"/>
        <source>Its keys, settings and saved state are removed from this computer permanently.</source>
        <translation>其金鑰、設定與儲存狀態將從此電腦永久移除。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileManagerDialog.cpp" line="350"/>
        <source>This cannot be undone. Anything stored only in &quot;%1&quot; will be lost.</source>
        <translation>此動作無法復原。僅儲存在「%1」中的任何資料都將遺失。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileManagerDialog.cpp" line="359"/>
        <source>Profile Is Open</source>
        <translation>設定檔已開啟</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileManagerDialog.cpp" line="360"/>
        <source>&quot;%1&quot; is open in another window. Close it first.</source>
        <translation>「%1」已在另一個視窗中開啟。請先關閉它。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileManagerDialog.cpp" line="378"/>
        <source>Cannot Delete Profile</source>
        <translation>無法刪除設定檔</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileManagerDialog.cpp" line="379"/>
        <source>The profile folder could not be removed:</source>
        <translation>無法移除設定檔資料夾：</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::QuitDialog</name>
    <message>
        <location filename="../../../../src/ui/dialog/QuitDialog.cpp" line="35"/>
        <source>Unsaved Files</source>
        <translation>未儲存的檔案</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/QuitDialog.cpp" line="82"/>
        <source>%1 files contain unsaved information.&lt;br/&gt;Save the changes before closing?</source>
        <translation>%1 個檔案包含未儲存的資訊。&lt;br/&gt;關閉前是否要儲存變更？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/QuitDialog.cpp" line="96"/>
        <source>Check the files you want to save:</source>
        <translation>勾選您想要儲存的檔案：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/QuitDialog.cpp" line="98"/>
        <source>Note</source>
        <translation>注意</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/QuitDialog.cpp" line="99"/>
        <source>If you don&apos;t save these files, all changes are lost.</source>
        <translation>如果您不儲存這些檔案，所有變更將會遺失。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::RecipientConfirm</name>
    <message numerus="yes">
        <location filename="../../../../src/ui/main_window/RecipientConfirm.cpp" line="60"/>
        <source>Key group, %n key(s)</source>
        <translation>
            <numerusform>金鑰群組，%n 個金鑰</numerusform>
        </translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::RevocationOptionsDialog</name>
    <message>
        <location filename="../../../../src/ui/dialog/RevocationOptionsDialog.cpp" line="42"/>
        <source>Revocation Reason (Code)</source>
        <translation>撤銷原因（代碼）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/RevocationOptionsDialog.cpp" line="43"/>
        <source>Revocation Reason (Text)</source>
        <translation>撤銷原因（文字）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/RevocationOptionsDialog.cpp" line="44"/>
        <source>Revocation Options</source>
        <translation>撤銷選項</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::RpgpEngineTab</name>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="697"/>
        <source>Unknown</source>
        <translation>未知</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="706"/>
        <source>GpgFrontend supports multiple OpenPGP backends. Alongside GnuPG, it can use a Rust-based engine (rPGP), giving you the freedom to choose the backend that best fits your needs. The details below describe the rPGP engine compiled into this build.</source>
        <translation>GpgFrontend 支援多種 OpenPGP 後端。除了 GnuPG 之外，它還可使用基於 Rust 的引擎（rPGP），讓您能自由選擇最適合需求的後端。以下詳細資訊說明本版本編譯的 rPGP 引擎。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="716"/>
        <source>Engine Version:</source>
        <translation>引擎版本：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="718"/>
        <source>Rust Compiler:</source>
        <translation>Rust 編譯器：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="721"/>
        <source>Target:</source>
        <translation>目標平台：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="725"/>
        <source>Build Profile:</source>
        <translation>建置設定：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="730"/>
        <source>rPGP Engine</source>
        <translation>rPGP 引擎</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="737"/>
        <source>Key Dependencies</source>
        <translation>主要依賴</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="754"/>
        <source>Copy Engine Information</source>
        <translation>複製引擎資訊</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::RpgpTab</name>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsRpgp.cpp" line="43"/>
        <source>Password Cache</source>
        <translation>密碼快取</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsRpgp.cpp" line="46"/>
        <source>Password Cache TTL (minutes):</source>
        <translation>密碼快取 TTL（分鐘）：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsRpgp.cpp" line="48"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsRpgp.cpp" line="55"/>
        <source> min</source>
        <translation> 分鐘</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsRpgp.cpp" line="50"/>
        <source>Idle time the rPGP engine keeps an entered passphrase cached. The window is renewed each time the passphrase is used.</source>
        <translation>rPGP 引擎保留已輸入通關片語快取的閒置時間。每次使用通關片語時，此時間窗口會重新計算。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsRpgp.cpp" line="53"/>
        <source>Password Cache Max TTL (minutes):</source>
        <translation>密碼快取最大 TTL（分鐘）：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsRpgp.cpp" line="57"/>
        <source>Absolute lifetime of a cached passphrase, measured from when it was first entered, regardless of use. Never shorter than the TTL.</source>
        <translation>快取通關片語的絕對生命週期，從首次輸入時開始計算，無論是否使用。不得短於 TTL。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsRpgp.cpp" line="61"/>
        <source>These options only apply to the rPGP engine&apos;s in-memory passphrase cache.</source>
        <translation>這些選項僅適用於 rPGP 引擎的記憶體內通關片語快取。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsRpgp.cpp" line="64"/>
        <source>Passphrase Prompt</source>
        <translation>通關片語提示</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsRpgp.cpp" line="68"/>
        <source>Passphrase Prompt Timeout (seconds):</source>
        <translation>通關片語提示逾時（秒）：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsRpgp.cpp" line="70"/>
        <source> s</source>
        <translation> 秒</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsRpgp.cpp" line="71"/>
        <source>Never</source>
        <translation>永不</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsRpgp.cpp" line="73"/>
        <source>Time the passphrase prompt waits for an answer before it closes itself and cancels the operation. Set to 0 to let it wait indefinitely.</source>
        <translation>通關片語提示等待回應的時間，超過後會自動關閉並取消操作。設為 0 可讓其無限等待。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsRpgp.cpp" line="78"/>
        <source>Applies to the passphrase prompt GpgFrontend shows for the rPGP engine. GnuPG keys are unlocked through pinentry, which has its own timeout.</source>
        <translation>此設定僅適用於 GpgFrontend 為 rPGP 引擎顯示的通關片語提示。GnuPG 金鑰透過 pinentry 解鎖，其有自身的超時設定。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsRpgp.cpp" line="82"/>
        <source>Passphrase Encryption</source>
        <translation>通關片語加密</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsRpgp.cpp" line="87"/>
        <source>Argon2 Parameters:</source>
        <translation>Argon2 參數：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsRpgp.cpp" line="88"/>
        <source>High memory, 2 GiB</source>
        <translation>高記憶體，2 GiB</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsRpgp.cpp" line="90"/>
        <source>Low memory, 64 MiB</source>
        <translation>低記憶體，64 MiB</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsRpgp.cpp" line="93"/>
        <source>How much work it takes to turn the passphrase into an encryption key. More memory makes a stolen message far more expensive to crack.</source>
        <translation>將通關片語轉換成加密金鑰所需的工作量。記憶體用量越多，遭竊的訊息被破解的代價就越高。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsRpgp.cpp" line="98"/>
        <source>Decrypting a message needs as much memory as encrypting it, on every machine that opens it. Choose the low-memory option if this computer or the recipient&apos;s cannot spare 2 GiB. This applies only to messages encrypted from now on. </source>
        <translation>解密訊息需要的記憶體與加密時一樣多，而且在每一台開啟該訊息的機器上皆如此。如果這台電腦或收件者的電腦無法提供 2 GiB，請選擇低記憶體選項。此設定僅適用於從現在起加密的訊息。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::SecretEntryPanel</name>
    <message>
        <location filename="../../../../src/ui/widgets/SecretEntryPanel.cpp" line="65"/>
        <source>Generate</source>
        <translation>產生</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/SecretEntryPanel.cpp" line="68"/>
        <source>Invent a strong passphrase and show it, so you can write it down</source>
        <translation>想出一個強大的通關片語並顯示，以便您抄寫下來</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/SecretEntryPanel.cpp" line="231"/>
        <source>Generate a strong passphrase</source>
        <translation>產生強大的通關片語</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/SecretEntryPanel.cpp" line="400"/>
        <source>A passphrase could not be generated.</source>
        <translation>無法產生通關片語。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/SecretEntryPanel.cpp" line="419"/>
        <source>Copied to the clipboard. Keep it somewhere safe: it cannot be recovered.</source>
        <translation>已複製到剪貼簿。請將其保存在安全的地方：之後無法恢復。</translation>
    </message>
    <message>
        <source>Copied to the clipboard. Save it somewhere safe now — it is not stored anywhere, and it cannot be recovered later.</source>
        <translation type="vanished">已複製到剪貼簿。現在請將其保存在安全的地方——它不會儲存在任何地方，且之後無法恢復。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::SetOwnerTrustLevel</name>
    <message>
        <location filename="../../../../src/ui/function/SetOwnerTrustLevel.cpp" line="47"/>
        <source>Undefined</source>
        <translation>未定義</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/SetOwnerTrustLevel.cpp" line="47"/>
        <source>Never</source>
        <translation>從不</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/SetOwnerTrustLevel.cpp" line="47"/>
        <source>Marginal</source>
        <translation>邊緣</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/SetOwnerTrustLevel.cpp" line="47"/>
        <source>Full</source>
        <translation>完全</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/SetOwnerTrustLevel.cpp" line="48"/>
        <source>Ultimate</source>
        <translation>終極</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/SetOwnerTrustLevel.cpp" line="73"/>
        <source>Modify Owner Trust Level</source>
        <translation>修改擁有者信任等級</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/SetOwnerTrustLevel.cpp" line="74"/>
        <source>Trust for the Key Pair:</source>
        <translation>金鑰對的信任度：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/SetOwnerTrustLevel.cpp" line="84"/>
        <source>Failed</source>
        <translation>失敗</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/SetOwnerTrustLevel.cpp" line="85"/>
        <source>Modify Owner Trust Level failed.</source>
        <translation>修改擁有者信任等級失敗。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::SettingsDialog</name>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="96"/>
        <source>General</source>
        <translation>一般</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="97"/>
        <source>Appearance</source>
        <translation>外觀</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="126"/>
        <source>Network</source>
        <translation>網路</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="98"/>
        <source>Key Databases</source>
        <translation>金鑰資料庫</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="89"/>
        <source>Application</source>
        <translation>應用程式</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="90"/>
        <source>Keys &amp; Engines</source>
        <translation>金鑰與引擎</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="91"/>
        <source>Features</source>
        <translation>功能</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="92"/>
        <source>System</source>
        <translation>系統</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="99"/>
        <source>GnuPG</source>
        <translation>GnuPG</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="100"/>
        <source>Advanced</source>
        <translation>進階</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="112"/>
        <source>startup</source>
        <translation>啟動</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="112"/>
        <source>confirm import</source>
        <translation>確認匯入</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="112"/>
        <source>language</source>
        <translation>語言</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="112"/>
        <source>locale</source>
        <translation>地區</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="113"/>
        <source>translation</source>
        <translation>翻譯</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="113"/>
        <source>data</source>
        <translation>資料</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="113"/>
        <source>cache</source>
        <translation>快取</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="117"/>
        <source>theme</source>
        <translation>主題</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="117"/>
        <source>icon</source>
        <translation>圖示</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="117"/>
        <source>font size</source>
        <translation>字型大小</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="117"/>
        <source>font family</source>
        <translation>字型</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="118"/>
        <source>toolbar</source>
        <translation>工具列</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="118"/>
        <source>actions</source>
        <translation>動作</translation>
    </message>
    <message>
        <source>instant messaging</source>
        <translation type="vanished">即時通訊</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="118"/>
        <source>text editor</source>
        <translation>文字編輯器</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="118"/>
        <source>status panel</source>
        <translation>狀態面板</translation>
    </message>
    <message>
        <source>text direction</source>
        <translation type="vanished">文字方向</translation>
    </message>
    <message>
        <source>right-to-left</source>
        <translation type="vanished">從右到左</translation>
    </message>
    <message>
        <source>rtl</source>
        <translation type="vanished">RTL</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="119"/>
        <source>arabic</source>
        <translation>阿拉伯文</translation>
    </message>
    <message>
        <source>hebrew</source>
        <translation type="vanished">希伯來文</translation>
    </message>
    <message>
        <source>persian</source>
        <translation type="vanished">波斯文</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="128"/>
        <source>proxy</source>
        <translation>代理</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="128"/>
        <source>socks</source>
        <translation>SOCKS</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="128"/>
        <source>http</source>
        <translation>HTTP</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="128"/>
        <source>timeout</source>
        <translation>逾時</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="129"/>
        <source>connection</source>
        <translation>連線</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="135"/>
        <source>keyring</source>
        <translation>金鑰環</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="135"/>
        <source>gpg home</source>
        <translation>GPG 家目錄</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="135"/>
        <source>database path</source>
        <translation>資料庫路徑</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="136"/>
        <source>built-in</source>
        <translation>內建</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="136"/>
        <source>default</source>
        <translation>預設</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="139"/>
        <source>Key Generation</source>
        <translation>金鑰產生</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="141"/>
        <source>profile</source>
        <translation>設定檔</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="141"/>
        <source>algorithm</source>
        <translation>演算法</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="141"/>
        <source>user id</source>
        <translation>使用者 ID</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="142"/>
        <source>quick generate</source>
        <translation>快速產生</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="142"/>
        <source>pattern</source>
        <translation>樣式</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="142"/>
        <source>new key</source>
        <translation>新金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="149"/>
        <source>gpgme</source>
        <translation>GPGME</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="149"/>
        <source>gpgconf</source>
        <translation>GPGConf</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="149"/>
        <source>binary path</source>
        <translation>二進位路徑</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="149"/>
        <source>custom install</source>
        <translation>自訂安裝</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="150"/>
        <source>password cache</source>
        <translation>密碼快取</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="150"/>
        <source>reload</source>
        <translation>重新載入</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="150"/>
        <source>restart</source>
        <translation>重新啟動</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="150"/>
        <source>gpg-agent</source>
        <translation>gpg-agent</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="151"/>
        <source>maintenance</source>
        <translation>維護</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="156"/>
        <source>rPGP</source>
        <translation>rPGP</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="156"/>
        <source>rust</source>
        <translation>Rust</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="136"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="156"/>
        <source>engine</source>
        <translation>引擎</translation>
    </message>
    <message>
        <source>Instant Messaging</source>
        <translation type="vanished">即時通訊</translation>
    </message>
    <message>
        <source>message book</source>
        <translation type="vanished">訊息簿</translation>
    </message>
    <message>
        <source>phrase</source>
        <translation type="vanished">短語</translation>
    </message>
    <message>
        <source>fingerprint</source>
        <translation type="vanished">指紋</translation>
    </message>
    <message>
        <source>token</source>
        <translation type="vanished">令牌</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="162"/>
        <source>security level</source>
        <translation>安全等級</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="162"/>
        <source>PIN</source>
        <translation>PIN</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="162"/>
        <source>keychain</source>
        <translation>鑰匙圈</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="163"/>
        <source>log level</source>
        <translation>日誌級別</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="163"/>
        <source>ring buffer</source>
        <translation>環形緩衝區</translation>
    </message>
    <message>
        <source>integrity check</source>
        <translation type="vanished">完整性檢查</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="163"/>
        <source>ENV.ini</source>
        <translation>ENV.ini</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="186"/>
        <source>Search settings…</source>
        <translation>搜尋設定…</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="239"/>
        <source>Settings</source>
        <translation>設定</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="445"/>
        <source>Restart Required</source>
        <translation>需要重新啟動</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="446"/>
        <source>Some of your changes only take effect after GpgFrontend restarts.</source>
        <translation>部分變更僅在重新啟動 GpgFrontend 後生效。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="448"/>
        <source>Some of your changes only take effect after the interface reloads.</source>
        <translation>部分變更僅在重新載入介面後生效。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="451"/>
        <source>Pages with changes that need this: %1.

Choose Cancel to discard everything you changed in this dialog and keep the current settings.</source>
        <translation>需要此操作的變更已於 %1 進行。

選擇「取消」以捨棄本對話方塊中的所有變更，並保留目前設定。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="456"/>
        <source>Save and Restart</source>
        <translation>儲存並重新啟動</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="456"/>
        <source>Save and Reload</source>
        <translation>儲存並重新載入</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="493"/>
        <source>Operations Still Running</source>
        <translation>操作仍在執行中</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="494"/>
        <source>Some key databases you changed or removed still have operations running:</source>
        <translation>您變更或移除的部分金鑰資料庫仍有操作正在執行：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="497"/>
        <source>They will finish against the key database as it was before. Apply the changes now?</source>
        <translation>這些操作將以變更前的金鑰資料庫狀態完成。要立即套用變更嗎？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="613"/>
        <source>System Default</source>
        <translation>系統預設</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="229"/>
        <source>Preferences</source>
        <translation>偏好設定</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::SigningKeysPicker</name>
    <message>
        <location filename="../../../../src/ui/dialog/KeysPicker.cpp" line="191"/>
        <source>Select Signing Key(s)</source>
        <translation>選擇簽署金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeysPicker.cpp" line="192"/>
        <source>Choose Signing Key(s) or Subkey(s)</source>
        <translation>選擇簽署金鑰或子金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeysPicker.cpp" line="193"/>
        <source>Select the private key(s) or specific signing subkey(s) to use for this operation. Expand a key to choose a particular subkey.</source>
        <translation>選擇用於此操作的私鑰或特定簽署子金鑰。展開金鑰以選擇特定的子金鑰。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeysPicker.cpp" line="196"/>
        <source>Confirm</source>
        <translation>確認</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeysPicker.cpp" line="196"/>
        <source>Cancel</source>
        <translation>取消</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeysPicker.cpp" line="196"/>
        <source>No Key Selected</source>
        <translation>未選擇金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeysPicker.cpp" line="197"/>
        <source>Please select at least one signing key or subkey.</source>
        <translation>請至少選擇一個簽署金鑰或子金鑰。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::SmartCardControllerDialog</name>
    <message>
        <source>Smart Card(s):</source>
        <translation type="vanished">智慧卡：</translation>
    </message>
    <message>
        <source>Key Stub(s) in Key Database(s):</source>
        <translation type="vanished">金鑰資料庫中的金鑰存根：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="166"/>
        <source>Change Name</source>
        <translation>變更姓名</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="168"/>
        <source>Change Language</source>
        <translation>變更語言</translation>
    </message>
    <message>
        <source>Change Gender</source>
        <translation type="vanished">變更性別</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="172"/>
        <source>Change Login Data</source>
        <translation>變更登入資料</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="174"/>
        <source>Change Public Key URL</source>
        <translation>變更公開金鑰網址</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="179"/>
        <source>Change PIN</source>
        <translation>變更 PIN 碼</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="181"/>
        <source>Change Admin PIN</source>
        <translation>變更管理員 PIN 碼</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="183"/>
        <source>Change Reset Code</source>
        <translation>變更重設碼</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="149"/>
        <source>Fetch</source>
        <translation>擷取</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="126"/>
        <source>Slot</source>
        <translation>插槽</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="135"/>
        <source>Key Info (ki)</source>
        <translation>金鑰資訊 (ki)</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="136"/>
        <source>Additional Auth (aac)</source>
        <translation>額外驗證 (aac)</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="137"/>
        <source>Biometric Terminal (bt)</source>
        <translation>生物識別終端 (bt)</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="138"/>
        <source>KDF Supported</source>
        <translation>支援 KDF</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="188"/>
        <source>Restart All Gpg-Agents</source>
        <translation>重新啟動所有 Gpg-Agent</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="147"/>
        <source>Generate Card Keys</source>
        <translation>產生智慧卡金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="150"/>
        <source>Refresh</source>
        <translation>重新整理</translation>
    </message>
    <message>
        <source>Operations</source>
        <translation type="vanished">操作</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="206"/>
        <source>Successful Operation</source>
        <translation>操作成功</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="207"/>
        <source>Restart all the GnuPG&apos;s components successfully</source>
        <translation>已成功重新啟動所有 GnuPG 元件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="210"/>
        <source>Failed Operation</source>
        <translation>操作失敗</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="211"/>
        <source>Failed to restart all or one of the GnuPG&apos;s component(s)</source>
        <translation>無法重新啟動所有或部分 GnuPG 元件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="241"/>
        <source>Generate card key failed.</source>
        <translation>產生智慧卡金鑰失敗。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="105"/>
        <source>Smart Card Controller</source>
        <translation>智慧卡控制器</translation>
    </message>
    <message>
        <source>OpenPGP Card Information</source>
        <translation type="vanished">OpenPGP 智慧卡資訊</translation>
    </message>
    <message>
        <source>Basic Information</source>
        <translation type="vanished">基本資訊</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="110"/>
        <source>Reader</source>
        <translation>讀卡機</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="111"/>
        <source>Serial Number</source>
        <translation>序號</translation>
    </message>
    <message>
        <source>Card Type</source>
        <translation type="vanished">卡片類型</translation>
    </message>
    <message>
        <source>Card Version</source>
        <translation type="vanished">卡片版本</translation>
    </message>
    <message>
        <source>App Type</source>
        <translation type="vanished">應用程式類型</translation>
    </message>
    <message>
        <source>App Version</source>
        <translation type="vanished">應用程式版本</translation>
    </message>
    <message>
        <source>Manufacturer ID</source>
        <translation type="vanished">製造商 ID</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="112"/>
        <source>Manufacturer</source>
        <translation>製造商</translation>
    </message>
    <message>
        <source>Card Holder</source>
        <translation type="vanished">持卡人</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="115"/>
        <source>Language</source>
        <translation>語言</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="116"/>
        <source>Sex</source>
        <translation>性別</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="119"/>
        <source>Signature Counter</source>
        <translation>簽章計數器</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="120"/>
        <source>CHV1 Cached</source>
        <translation>CHV1 已快取</translation>
    </message>
    <message>
        <source>CHV Max Length</source>
        <translation type="vanished">CHV 最大長度</translation>
    </message>
    <message>
        <source>CHV Retry Left</source>
        <translation type="vanished">CHV 剩餘重試次數</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="121"/>
        <source>KDF Status</source>
        <translation>KDF 狀態</translation>
    </message>
    <message>
        <source>UIF</source>
        <translation type="vanished">UIF</translation>
    </message>
    <message>
        <source>Sign</source>
        <translation type="vanished">簽章</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="362"/>
        <source>Enabled</source>
        <translation>已啟用</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="363"/>
        <source>Disabled</source>
        <translation>已停用</translation>
    </message>
    <message>
        <source>Encrypt</source>
        <translation type="vanished">加密</translation>
    </message>
    <message>
        <source>Authenticate</source>
        <translation type="vanished">驗證</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="139"/>
        <source>Status Indicator</source>
        <translation>狀態指示器</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="143"/>
        <source>No card detected</source>
        <translation>未偵測到智慧卡</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="145"/>
        <source>Cardholder</source>
        <translation>持卡人</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="146"/>
        <source>Access Codes</source>
        <translation>存取碼</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="148"/>
        <source>Move Key to Card</source>
        <translation>將金鑰移至智慧卡</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="151"/>
        <source>More Actions</source>
        <translation>更多操作</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="170"/>
        <source>Change Sex</source>
        <translation>變更性別</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="215"/>
        <source>Open GnuPG Smart Card HOWTO</source>
        <translation>開啟 GnuPG 智慧卡 HOWTO</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="310"/>
        <source>Unnamed Card</source>
        <translation>未命名卡片</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="324"/>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="326"/>
        <source>%1, version %2</source>
        <translation>%1，版本 %2</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="329"/>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="330"/>
        <source>Not set</source>
        <translation>未設定</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="333"/>
        <source>● Ready</source>
        <translation>● 就緒</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="345"/>
        <source>PIN</source>
        <translation>PIN</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="345"/>
        <source>Reset Code</source>
        <translation>重設碼</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="346"/>
        <source>Admin PIN</source>
        <translation>管理員 PIN</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="352"/>
        <source>%1 n/a</source>
        <translation>%1 不適用</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="356"/>
        <source>%1 %2 left</source>
        <translation>剩餘 %1 %2</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="359"/>
        <source>%1 retries left, maximum length %2</source>
        <translation>剩餘 %1 次重試，最大長度 %2</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="365"/>
        <source>User Interaction Flag — Sign: %1 · Encrypt: %2 · Authenticate: %3</source>
        <translation>使用者互動旗標 — 簽章：%1 · 加密：%2 · 驗證：%3</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="410"/>
        <source>N/A</source>
        <translation>不適用</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="486"/>
        <source>Read the GnuPG Smart Card HOWTO</source>
        <translation>閱讀 GnuPG 智慧卡 HOWTO</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="576"/>
        <source>No Card</source>
        <translation>無卡片</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="577"/>
        <source>No smart card is currently selected.</source>
        <translation>目前未選取智慧卡。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="584"/>
        <source>Not Supported</source>
        <translation>不支援</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="585"/>
        <source>Moving a key to a smart card is only supported for GnuPG key databases. The rpgp engine is not supported for this feature.</source>
        <translation>僅 GnuPG 金鑰資料庫支援將金鑰移至智慧卡。此功能不支援 rpgp 引擎。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="607"/>
        <source>Cardholder&apos;s Surname</source>
        <translation>持卡人姓氏</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="608"/>
        <source>Please enter your surname (e.g., Lee):</source>
        <translation>請輸入您的姓氏（例如：Lee）：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="613"/>
        <source>Cardholder&apos;s Given Name</source>
        <translation>持卡人名字</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="614"/>
        <source>Please enter your given name (e.g., Chris):</source>
        <translation>請輸入您的名字（例如：Chris）：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="623"/>
        <source>Too Long</source>
        <translation>過長</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="624"/>
        <source>Combined name too long (max 39 characters).</source>
        <translation>組合名稱過長（最多 39 個字元）。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="639"/>
        <source>Male</source>
        <translation>男</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="639"/>
        <source>Female</source>
        <translation>女</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="643"/>
        <source>Select sex to store in &apos;%1&apos;</source>
        <translation>選擇要儲存於「%1」的性別</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="658"/>
        <source>Enter new value for attribute &apos;%1&apos;</source>
        <translation>輸入屬性「%1」的新值</translation>
    </message>
    <message>
        <source>Status</source>
        <translation type="vanished">狀態</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="376"/>
        <source>Not enabled</source>
        <translation>未啟用</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="379"/>
        <source>Enabled (no protection)</source>
        <translation>已啟用（無保護）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="382"/>
        <source>Enabled with salt protection</source>
        <translation>已啟用（含鹽值保護）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="317"/>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="385"/>
        <source>Unknown</source>
        <translation>未知</translation>
    </message>
    <message>
        <source>Key Information</source>
        <translation type="vanished">金鑰資訊</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="396"/>
        <source>No key information available.</source>
        <translation>無可用的金鑰資訊。</translation>
    </message>
    <message>
        <source>No.</source>
        <translation type="vanished">編號</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="127"/>
        <source>Fingerprint</source>
        <translation>指紋</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="126"/>
        <source>Created</source>
        <translation>建立日期</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="127"/>
        <source>Grip</source>
        <translation>Grip</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="126"/>
        <source>Type</source>
        <translation>類型</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="107"/>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="113"/>
        <source>Card</source>
        <translation>卡片</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="109"/>
        <source>Identity</source>
        <translation>身分</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="114"/>
        <source>Application</source>
        <translation>應用程式</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="118"/>
        <source>Access &amp; Status</source>
        <translation>存取與狀態</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="123"/>
        <source>Keys on Card</source>
        <translation>卡片上的金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="126"/>
        <source>Algorithm</source>
        <translation>演算法</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="126"/>
        <source>Usage</source>
        <translation>用途</translation>
    </message>
    <message>
        <source>Curve</source>
        <translation type="vanished">曲線</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="134"/>
        <source>Extended Capabilities</source>
        <translation>擴充功能</translation>
    </message>
    <message>
        <source>Key Info (ki): %1</source>
        <translation type="vanished">金鑰資訊 (ki): %1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="371"/>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="425"/>
        <source>Yes</source>
        <translation>是</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="371"/>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="426"/>
        <source>No</source>
        <translation>否</translation>
    </message>
    <message>
        <source>Additional Auth (aac): %1</source>
        <translation type="vanished">額外驗證 (aac): %1</translation>
    </message>
    <message>
        <source>Biometric Terminal (bt): %1</source>
        <translation type="vanished">生物識別終端 (bt): %1</translation>
    </message>
    <message>
        <source>KDF Supported: %1</source>
        <translation type="vanished">支援 KDF: %1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="141"/>
        <source>Additional Info</source>
        <translation>額外資訊</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="468"/>
        <source>No OpenPGP Smart Card Found</source>
        <translation>未找到 OpenPGP 智慧卡</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="473"/>
        <source>No OpenPGP-compatible smart card has been detected.</source>
        <translation>未偵測到相容於 OpenPGP 的智慧卡。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="474"/>
        <source>An OpenPGP Smart Card is a physical device that securely stores your private cryptographic keys and can be used for digital signing, encryption, and authentication. Popular examples include YubiKey, Nitrokey, and other GnuPG-compatible tokens.</source>
        <translation>OpenPGP 智慧卡是一種實體裝置，可安全地儲存您的私密金鑰，並可用於數位簽章、加密與驗證。常見的例子包括 YubiKey、Nitrokey 以及其他相容於 GnuPG 的權杖 (Token)。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="480"/>
        <source>Make sure your card is inserted and properly recognized by the system. You can also try reconnecting the card or restarting the application.</source>
        <translation>請確保您的卡片已插入並被系統正確識別。您也可以嘗試重新連接卡片或重新啟動應用程式。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="495"/>
        <source>Note: Smart card support of GpgFrontend requires GnuPG version 2.3.0 or later.</source>
        <translation>注意：GpgFrontend 的智慧卡支援功能需要 GnuPG 2.3.0 或更高版本。</translation>
    </message>
    <message>
        <source>Read the GnuPG Smart Card HOWTO: </source>
        <translation type="vanished">閱讀 GnuPG 智慧卡使用指南 (HOWTO)：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="642"/>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="657"/>
        <source>Modify Card Attribute</source>
        <translation>修改卡片屬性</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="676"/>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="690"/>
        <source>Success</source>
        <translation>成功</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="677"/>
        <source>Attribute operation completed successfully.</source>
        <translation>屬性操作已成功完成。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="240"/>
        <source>Error</source>
        <translation>錯誤</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="691"/>
        <source>PIN operation completed successfully.</source>
        <translation>PIN 操作已成功完成。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="668"/>
        <source>Not known</source>
        <translation>未知</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="668"/>
        <source>Not applicable</source>
        <translation>不適用</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="195"/>
        <source>Restarting</source>
        <translation>正在重新啟動</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::StatusDockPresenter</name>
    <message>
        <location filename="../../../../src/ui/widgets/StatusDockPresenter.cpp" line="522"/>
        <source>Expand</source>
        <translation>展開</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/StatusDockPresenter.cpp" line="522"/>
        <source>Collapse</source>
        <translation>收合</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/StatusDockPresenter.cpp" line="523"/>
        <location filename="../../../../src/ui/widgets/StatusDockPresenter.cpp" line="539"/>
        <source>Expand Status Panel</source>
        <translation>展開狀態面板</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/StatusDockPresenter.cpp" line="524"/>
        <source>Collapse Status Panel</source>
        <translation>收合狀態面板</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/StatusDockPresenter.cpp" line="574"/>
        <source>Close Status Panel</source>
        <translation>關閉狀態面板</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::StatusIndicatorInfo</name>
    <message>
        <location filename="../../../../src/ui/widgets/StatusIndicatorInfo.cpp" line="57"/>
        <source>Click to manage profiles.</source>
        <translation>按一下管理設定檔。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/StatusIndicatorInfo.cpp" line="62"/>
        <source>Click to see the full status.</source>
        <translation>按一下查看完整狀態。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/StatusIndicatorInfo.cpp" line="74"/>
        <source>Profile</source>
        <translation>設定檔</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/StatusIndicatorInfo.cpp" line="82"/>
        <source>%1 (temporary)</source>
        <translation>%1（暫時）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/StatusIndicatorInfo.cpp" line="89"/>
        <source>Opened from a file, and not kept on this computer. Closing asks whether to save the changes back into it.</source>
        <translation>從檔案開啟，未保留在此電腦上。關閉時會詢問是否要將變更儲存回該檔案。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/StatusIndicatorInfo.cpp" line="94"/>
        <source>Not kept on this computer. Everything in it is destroyed when this window closes.</source>
        <translation>未保留在此電腦上。此視窗關閉時，其中的所有內容都會被銷毀。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/StatusIndicatorInfo.cpp" line="99"/>
        <source>This window&apos;s profile — its own settings, keys and saved state</source>
        <translation>此視窗的設定檔 — 其自身的設定、金鑰與已儲存狀態</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/StatusIndicatorInfo.cpp" line="110"/>
        <source>Kept in %1.</source>
        <translation>保留在 %1。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/StatusIndicatorInfo.cpp" line="118"/>
        <source>This profile&apos;s own key is held in memory only.</source>
        <translation>此設定檔自身的金鑰僅保留在記憶體中。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/StatusIndicatorInfo.cpp" line="142"/>
        <source>Current OpenPGP backend and version</source>
        <translation>目前的 OpenPGP 後端與版本</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/StatusIndicatorInfo.cpp" line="146"/>
        <source>Key database: %1</source>
        <translation>金鑰資料庫：%1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/StatusIndicatorInfo.cpp" line="163"/>
        <source>Portable Mode</source>
        <translation>可攜式模式</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/StatusIndicatorInfo.cpp" line="165"/>
        <source>Installed Mode</source>
        <translation>已安裝模式</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/StatusIndicatorInfo.cpp" line="170"/>
        <source>Running from the folder it was unpacked into, taking its settings and keys along with it.</source>
        <translation>從解壓縮的資料夾中執行，並攜帶其設定與金鑰。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/StatusIndicatorInfo.cpp" line="174"/>
        <source>Installed on this computer, with its settings and keys kept in this user&apos;s data folder.</source>
        <translation>已安裝在此電腦上，其設定與金鑰保留在此使用者的資料夾中。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/StatusIndicatorInfo.cpp" line="178"/>
        <source>This profile keeps its own keys, separate from the rest of the computer.</source>
        <translation>此設定檔擁有自己的金鑰，與電腦其他部分分開。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::StatusTab</name>
    <message>
        <source>Application Status</source>
        <translation type="vanished">應用程式狀態</translation>
    </message>
    <message>
        <source>Default</source>
        <translation type="vanished">預設</translation>
    </message>
    <message>
        <source>Standard</source>
        <translation type="vanished">標準</translation>
    </message>
    <message>
        <source>Enhanced</source>
        <translation type="vanished">增強</translation>
    </message>
    <message>
        <source>High</source>
        <translation type="vanished">高</translation>
    </message>
    <message>
        <source>Unknown</source>
        <translation type="vanished">未知</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="488"/>
        <source>Portable Mode</source>
        <translation>可攜模式</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="488"/>
        <source>Installed Mode</source>
        <translation>安裝模式</translation>
    </message>
    <message>
        <source>Self-Check Active</source>
        <translation type="vanished">自我檢查已啟用</translation>
    </message>
    <message>
        <source>Self-Check Disabled</source>
        <translation type="vanished">自我檢查已停用</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="614"/>
        <source>Active</source>
        <translation>已啟用</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="614"/>
        <source>Disabled</source>
        <translation>已停用</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="623"/>
        <source>Default Pinentry Program</source>
        <translation>預設 Pinentry 程式</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="464"/>
        <source>Secure Level:</source>
        <translation>安全層級：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="461"/>
        <source>Application Key Protection:</source>
        <translation>應用程式金鑰保護：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="468"/>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="490"/>
        <source>System Credential Store:</source>
        <translation>系統憑證儲存庫：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="469"/>
        <source>Unavailable</source>
        <translation>無法使用</translation>
    </message>
    <message>
        <source>Credential Store Detail:</source>
        <translation type="vanished">憑證儲存庫詳細資訊：</translation>
    </message>
    <message>
        <source>Security Level:</source>
        <translation type="vanished">安全性層級：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="487"/>
        <source>Running Mode:</source>
        <translation>執行模式：</translation>
    </message>
    <message>
        <source>Self-Check Status:</source>
        <translation type="vanished">自我檢查狀態：</translation>
    </message>
    <message>
        <source>GnuPG Home Path Detail:</source>
        <translation type="vanished">GnuPG 家目錄路徑詳細資訊：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="613"/>
        <source>GnuPG Offline Mode:</source>
        <translation>GnuPG 離線模式：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="621"/>
        <source>Pinentry Program Path:</source>
        <translation>Pinentry 程式路徑：</translation>
    </message>
    <message>
        <source>Profile:</source>
        <translation type="vanished">設定檔：</translation>
    </message>
    <message>
        <source>Profile Type:</source>
        <translation type="vanished">設定檔類型：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="580"/>
        <source>Profile Folder:</source>
        <translation>設定檔資料夾：</translation>
    </message>
    <message>
        <source>Keys:</source>
        <translation type="vanished">金鑰：</translation>
    </message>
    <message>
        <source>Inside this profile</source>
        <translation type="vanished">此設定檔內</translation>
    </message>
    <message>
        <source>System keyring</source>
        <translation type="vanished">系統金鑰環</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="587"/>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="589"/>
        <source>Workspace:</source>
        <translation>工作區：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="587"/>
        <source>None</source>
        <translation>無</translation>
    </message>
    <message>
        <source>Profile Layout Version:</source>
        <translation type="vanished">設定檔佈局版本：</translation>
    </message>
    <message>
        <source>Imported From Package:</source>
        <translation type="vanished">從套件匯入：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="599"/>
        <source>Profiles Folder:</source>
        <translation>設定檔資料夾：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="574"/>
        <source>Profile</source>
        <translation>設定檔</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="479"/>
        <source>GnuPG Home:</source>
        <translation>GnuPG 主目錄：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="480"/>
        <source>Unusable</source>
        <translation>無法使用</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="494"/>
        <source>Application</source>
        <translation>應用程式</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="502"/>
        <source>Profile ID:</source>
        <translation>設定檔 ID：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="513"/>
        <source>Session Storage:</source>
        <translation>工作階段儲存：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="524"/>
        <source>Profile Key:</source>
        <translation>設定檔金鑰：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="525"/>
        <source>Held in memory only</source>
        <translation>僅保留在記憶體中</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="526"/>
        <source>The key that protects this profile&apos;s own saved data is never written here. Your OpenPGP keys are a separate thing and do live in the session storage above, because GnuPG needs real files for them.</source>
        <translation>保護此設定檔自身儲存資料的金鑰絕不會寫入此處。您的 OpenPGP 金鑰是另一回事，它們確實存在於上方的工作階段儲存中，因為 GnuPG 需要實際檔案來存放它們。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="539"/>
        <source>Profile Key Rotation:</source>
        <translation>設定檔金鑰輪替：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="540"/>
        <source>On a schedule</source>
        <translation>依排程</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="541"/>
        <source>New saved data uses the current period&apos;s key, and the keys that open what earlier periods wrote are kept alongside it.</source>
        <translation>新儲存的資料使用目前期間的金鑰，而可開啟先前期間所寫資料的金鑰會與其一同保留。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="551"/>
        <source>Profile Format Version:</source>
        <translation>設定檔格式版本：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="561"/>
        <source>Profile File:</source>
        <translation>設定檔檔案：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="570"/>
        <source>Imported From:</source>
        <translation>匯入自：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="603"/>
        <source>Folders</source>
        <translation>資料夾</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="609"/>
        <source>Available</source>
        <translation>可用</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="628"/>
        <source>OpenPGP Engines</source>
        <translation>OpenPGP 引擎</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="649"/>
        <source>Needs Attention</source>
        <translation>需要處理</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="650"/>
        <source>At a Glance</source>
        <translation>概覽</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="667"/>
        <source>More details</source>
        <translation>更多詳細資訊</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="667"/>
        <source>Details</source>
        <translation>詳細資訊</translation>
    </message>
    <message>
        <source>Supported OpenPGP Engines</source>
        <translation type="vanished">支援的 OpenPGP 引擎</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="672"/>
        <source>Copy Status Information</source>
        <translation>複製狀態資訊</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="680"/>
        <source>These values reflect the current startup environment and may help when reporting issues.</source>
        <translation>這些數值反映目前的啟動環境，在回報問題時可能有所幫助。</translation>
    </message>
    <message>
        <source>Tip: These values reflect the current startup environment and may help when reporting issues.</source>
        <translation type="vanished">提示：這些數值反映了目前的啟動環境，可能有助於回報問題。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::SubkeyGenerateDialog</name>
    <message>
        <source>Tipps: if the key pair has a passphrase, the subkey&apos;s passphrase must be equal to it.</source>
        <translation type="vanished">提示：若金鑰對設有通行片語，則子金鑰的通行片語必須與其相同。</translation>
    </message>
    <message>
        <source>Generate New Subkey</source>
        <translation type="vanished">產生新子金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/SubkeyGenerateDialog.cpp" line="134"/>
        <source>Authentication</source>
        <translation>驗證</translation>
    </message>
    <message>
        <source>Algorithm</source>
        <translation type="vanished">演算法</translation>
    </message>
    <message>
        <source>Key Length</source>
        <translation type="vanished">金鑰長度</translation>
    </message>
    <message>
        <source>Expire Date</source>
        <translation type="vanished">過期日期</translation>
    </message>
    <message>
        <source>Usage</source>
        <translation type="vanished">用途</translation>
    </message>
    <message>
        <source>Encrypt</source>
        <translation type="vanished">加密</translation>
    </message>
    <message>
        <source>Sign</source>
        <translation type="vanished">簽章</translation>
    </message>
    <message>
        <source>Non Expired</source>
        <translation type="vanished">永不過期</translation>
    </message>
    <message>
        <source>No Passphrase</source>
        <translation type="vanished">無通行片語</translation>
    </message>
    <message>
        <source>Second Algorithm</source>
        <translation type="vanished">第二演算法</translation>
    </message>
    <message>
        <source>Second Key Length</source>
        <translation type="vanished">第二金鑰長度</translation>
    </message>
    <message>
        <source>Note: post-quantum (PQC) subkey algorithms are unavailable here because the primary key uses the v4 key format. Generate a v6 key to use PQC algorithms.</source>
        <translation type="vanished">注意：由於主金鑰使用 v4 金鑰格式，此處不提供後量子 (PQC) 子金鑰演算法。若要使用 PQC 演算法，請產生 v6 金鑰。</translation>
    </message>
    <message>
        <source>Please give a valid subkey algorithm.</source>
        <translation type="vanished">請提供有效的子金鑰演算法。</translation>
    </message>
    <message>
        <source>Please give a valid second algorithm.</source>
        <translation type="vanished">請提供有效的第二演算法。</translation>
    </message>
    <message>
        <source>Time to subkey expiration must not be less than 120 seconds.</source>
        <translation type="vanished">子金鑰到期時間不得少於 120 秒。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/SubkeyGenerateDialog.cpp" line="86"/>
        <source>Without a passphrase</source>
        <translation>不使用通行片語</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/SubkeyGenerateDialog.cpp" line="95"/>
        <location filename="../../../../src/ui/dialog/key_generate/SubkeyGenerateDialog.cpp" line="108"/>
        <location filename="../../../../src/ui/dialog/key_generate/SubkeyGenerateDialog.cpp" line="341"/>
        <source>Add Subkey</source>
        <translation>新增子金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/SubkeyGenerateDialog.cpp" line="109"/>
        <source>A new subkey for %1 (%2). Others who have your public key need its updated copy to use it.</source>
        <translation>已為 %1 (%2) 新增子金鑰。其他擁有您公鑰的人需要更新後的副本才能使用它。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/SubkeyGenerateDialog.cpp" line="121"/>
        <source>What is the subkey for?</source>
        <translation>子金鑰的用途是什麼？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/SubkeyGenerateDialog.cpp" line="129"/>
        <source>Encryption</source>
        <translation>加密</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/SubkeyGenerateDialog.cpp" line="130"/>
        <source>For messages and files others send to you.</source>
        <translation>用於他人傳送給您的訊息和檔案。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/SubkeyGenerateDialog.cpp" line="131"/>
        <source>Signing</source>
        <translation>簽署</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/SubkeyGenerateDialog.cpp" line="132"/>
        <source>For signing everyday, so the primary key can be kept somewhere safer.</source>
        <translation>用於日常簽署，讓主金鑰可以保存在更安全的地方。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/SubkeyGenerateDialog.cpp" line="135"/>
        <source>For logging in, for example over SSH.</source>
        <translation>用於登入，例如透過 SSH。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/SubkeyGenerateDialog.cpp" line="145"/>
        <source>Not available for this key.</source>
        <translation>此金鑰不適用。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/SubkeyGenerateDialog.cpp" line="161"/>
        <location filename="../../../../src/ui/dialog/key_generate/SubkeyGenerateDialog.cpp" line="219"/>
        <source>Choose the algorithm, key length and usage yourself.</source>
        <translation>自行選擇演算法、金鑰長度與用途。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/SubkeyGenerateDialog.cpp" line="178"/>
        <source>Expires</source>
        <translation>到期</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/SubkeyGenerateDialog.cpp" line="189"/>
        <source>GnuPG asks for the key pair&apos;s passphrase. The subkey is protected by the same one.</source>
        <translation>GnuPG 會要求輸入金鑰對的通關片語。子金鑰會受到同一個通關片語保護。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/SubkeyGenerateDialog.cpp" line="201"/>
        <source>Post-quantum subkeys are not offered: this key uses the v4 key format. Generate a v6 key to use them.</source>
        <translation>不提供後量子子金鑰：此金鑰使用 v4 金鑰格式。請產生 v6 金鑰以使用後量子子金鑰。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/SubkeyGenerateDialog.cpp" line="210"/>
        <source>Generate</source>
        <translation>產生</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/SubkeyGenerateDialog.cpp" line="217"/>
        <source>Expert Mode</source>
        <translation>專家模式</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/SubkeyGenerateDialog.cpp" line="342"/>
        <source>The subkey would expire in less than two minutes. Choose a later date.</source>
        <translation>子金鑰將在不到兩分鐘內到期。請選擇較晚的日期。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/SubkeyGenerateDialog.cpp" line="353"/>
        <source>Generating</source>
        <translation>產生中</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/SubkeyGenerateDialog.cpp" line="364"/>
        <source>Error</source>
        <translation>錯誤</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/SubkeyGenerateDialog.cpp" line="365"/>
        <source>Unknown error occurred</source>
        <translation>發生未知錯誤</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/SubkeyGenerateDialog.cpp" line="391"/>
        <source>Subkey Added</source>
        <translation>已新增子金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/SubkeyGenerateDialog.cpp" line="392"/>
        <source>The subkey was generated and added to the key pair.</source>
        <translation>子金鑰已產生並新增至金鑰對。</translation>
    </message>
    <message>
        <source>Success</source>
        <translation type="vanished">成功</translation>
    </message>
    <message>
        <source>Subkey generation completed successfully.</source>
        <translation type="vanished">子金鑰產生成功。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::TextEdit</name>
    <message>
        <location filename="../../../../src/ui/widgets/TextEdit.cpp" line="185"/>
        <location filename="../../../../src/ui/widgets/TextEdit.cpp" line="214"/>
        <location filename="../../../../src/ui/widgets/TextEdit.cpp" line="660"/>
        <source>Warning</source>
        <translation>警告</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/TextEdit.cpp" line="186"/>
        <location filename="../../../../src/ui/widgets/TextEdit.cpp" line="215"/>
        <source>Cannot read file %1:
%2.</source>
        <translation>無法讀取檔案 %1：
%2。</translation>
    </message>
    <message>
        <source>Open file</source>
        <translation type="vanished">開啟檔案</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/TextEdit.cpp" line="96"/>
        <location filename="../../../../src/ui/widgets/TextEdit.cpp" line="104"/>
        <source>Open File</source>
        <translation>開啟檔案</translation>
    </message>
    <message>
        <source>Error</source>
        <translation type="vanished">錯誤</translation>
    </message>
    <message>
        <source>Cannot open this file. Please make sure that this is a regular file and it&apos;s readable.</source>
        <translation type="vanished">無法開啟此檔案。請確保這是一個一般檔案且可讀取。</translation>
    </message>
    <message>
        <source>Cannot open this file. The file is TOO LARGE (&gt;1MB) for GpgFrontend Text Editor.</source>
        <translation type="vanished">無法開啟此檔案。檔案過大（&gt;1MB），超過 GpgFrontend 文字編輯器的限制。</translation>
    </message>
    <message>
        <source>File Open Error</source>
        <translation type="vanished">檔案開啟錯誤</translation>
    </message>
    <message>
        <source>The file &quot;%1&quot; could not be opened.</source>
        <translation type="vanished">無法開啟檔案 &quot;%1&quot;。</translation>
    </message>
    <message>
        <source>Binary File Detected</source>
        <translation type="vanished">偵測到二進位檔案</translation>
    </message>
    <message>
        <source>The file &quot;%1&quot; appears to be a binary file and will not be opened.</source>
        <translation type="vanished">檔案 &quot;%1&quot; 似乎是二進位檔案，將不會被開啟。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/TextEdit.cpp" line="128"/>
        <source>Unknown Tab Type</source>
        <translation>未知的頁籤類型</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/TextEdit.cpp" line="129"/>
        <source>The current tab has an unknown type. Cannot save.</source>
        <translation>目前的頁籤類型未知。無法儲存。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/TextEdit.cpp" line="148"/>
        <source>Unsupported Operation</source>
        <translation>不支援的操作</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/TextEdit.cpp" line="149"/>
        <source>Saving is not supported for tabs of type &apos;%1&apos;.</source>
        <translation>不支援對頁籤類型 &apos;%1&apos; 進行檔案儲存操作。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/TextEdit.cpp" line="254"/>
        <source>Save File</source>
        <translation>儲存檔案</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/TextEdit.cpp" line="339"/>
        <source>Unsaved Document</source>
        <translation>未儲存的文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/TextEdit.cpp" line="340"/>
        <source>The document &quot;%1&quot; has been modified. Do you want to save your changes?</source>
        <translation>文件 &quot;%1&quot; 已被修改。您要儲存變更嗎？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/TextEdit.cpp" line="343"/>
        <source>Note:</source>
        <translation>注意：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/TextEdit.cpp" line="344"/>
        <source>If you don&apos;t save, your changes will be lost.</source>
        <translation>如果您不儲存這些檔案，所有變更都將遺失。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/TextEdit.cpp" line="660"/>
        <source>No document to print.</source>
        <translation>沒有可列印的文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/TextEdit.cpp" line="218"/>
        <source>Cannot save &quot;%1&quot;.
%2</source>
        <translation>無法儲存「%1」。
%2</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::TextEditTabWidget</name>
    <message>
        <location filename="../../../../src/ui/widgets/TextEditTabWidget.cpp" line="352"/>
        <location filename="../../../../src/ui/widgets/TextEditTabWidget.cpp" line="370"/>
        <location filename="../../../../src/ui/widgets/TextEditTabWidget.cpp" line="375"/>
        <location filename="../../../../src/ui/widgets/TextEditTabWidget.cpp" line="402"/>
        <source>File Open Error</source>
        <translation>檔案開啟錯誤</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/TextEditTabWidget.cpp" line="298"/>
        <source>The file &quot;%1&quot; could not be opened.</source>
        <translation>無法開啟檔案「%1」。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/TextEditTabWidget.cpp" line="171"/>
        <source>Close</source>
        <translation>關閉</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/TextEditTabWidget.cpp" line="172"/>
        <source>Copy Path</source>
        <translation>複製路徑</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/TextEditTabWidget.cpp" line="173"/>
        <source>Reveal in File Browser</source>
        <translation>在檔案瀏覽器中顯示</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/TextEditTabWidget.cpp" line="278"/>
        <source>The file does not exist.</source>
        <translation>檔案不存在。</translation>
    </message>
    <message>
        <source>The file &quot;%1&quot; is larger than 1 MB and will not be opened in the text editor.</source>
        <translation type="vanished">檔案「%1」大於 1 MB，將不會在文字編輯器中開啟。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/TextEditTabWidget.cpp" line="287"/>
        <source>The file &quot;%1&quot; is larger than 4 MB and will not be opened in the text editor.</source>
        <translation>檔案「%1」大於 4 MB，將不會在文字編輯器中開啟。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/TextEditTabWidget.cpp" line="306"/>
        <source>The file &quot;%1&quot; appears to be a binary file and will not be opened.</source>
        <translation>檔案「%1」似乎是二進位檔案，將不會開啟。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/TextEditTabWidget.cpp" line="353"/>
        <source>The file &quot;%1&quot; does not exist.</source>
        <translation>檔案「%1」不存在。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/TextEditTabWidget.cpp" line="575"/>
        <source>Select Default Path</source>
        <translation>選擇預設路徑</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/TextEditTabWidget.cpp" line="645"/>
        <location filename="../../../../src/ui/widgets/TextEditTabWidget.cpp" line="1201"/>
        <source>Workspace</source>
        <translation>工作區</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/TextEditTabWidget.cpp" line="1173"/>
        <source>Directory Permission Denied</source>
        <translation>目錄存取權限遭拒</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/TextEditTabWidget.cpp" line="1174"/>
        <source>You do not have permission to access the directory &quot;%1&quot;.</source>
        <translation>您沒有存取目錄「%1」的權限。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/TextEditTabWidget.cpp" line="1196"/>
        <source>Root</source>
        <translation>根目錄</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/TextEditTabWidget.cpp" line="175"/>
        <source>Show Open Tabs</source>
        <translation>顯示開啟的分頁</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/TextEditTabWidget.cpp" line="1333"/>
        <source>Not saved to a file</source>
        <translation>尚未儲存至檔案</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/TextEditTabWidget.cpp" line="1335"/>
        <source>Unsaved changes</source>
        <translation>未儲存的變更</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/TextEditTabWidget.cpp" line="1404"/>
        <source>Close Others</source>
        <translation>關閉其他</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/TextEditTabWidget.cpp" line="1405"/>
        <source>Close to the Right</source>
        <translation>關閉右側</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/TextEditTabWidget.cpp" line="1406"/>
        <source>Close to the Left</source>
        <translation>關閉左側</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/TextEditTabWidget.cpp" line="1407"/>
        <source>Close Unmodified</source>
        <translation>關閉未修改</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/TextEditTabWidget.cpp" line="1408"/>
        <source>Close All</source>
        <translation>全部關閉</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/TextEditTabWidget.cpp" line="1413"/>
        <source>Copy Name</source>
        <translation>複製名稱</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::TranslatorsTab</name>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="387"/>
        <source>Thanks to all translators</source>
        <translation>感謝所有翻譯人員</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="397"/>
        <source>Translator information is not available.</source>
        <translation>無法取得翻譯人員資訊。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="401"/>
        <source>If you want to help improve localization, please read the &lt;a href=&apos;https://gpgfrontend.bktus.com/appendix/translate-interface/&apos;&gt;translation guide&lt;/a&gt;.!</source>
        <translation>如果您想協助改善本地化，請閱讀&lt;a href=&apos;https://gpgfrontend.bktus.com/appendix/translate-interface/&apos;&gt;翻譯指南&lt;/a&gt;。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::WaitingDialog</name>
    <message>
        <location filename="../../../../src/ui/dialog/WaitingDialog.cpp" line="46"/>
        <source>Cancel</source>
        <translation>取消</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/WaitingDialog.cpp" line="82"/>
        <source>Cancelling...</source>
        <translation>取消中...</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::Wizard</name>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="222"/>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="229"/>
        <source>Welcome to GpgFrontend</source>
        <translation>歡迎使用 GpgFrontend</translation>
    </message>
</context>
<context>
    <name>GpgKey</name>
    <message>
        <location filename="../../../../src/core/model/GpgKey.cpp" line="108"/>
        <source>Unknown</source>
        <translation>未知</translation>
    </message>
    <message>
        <location filename="../../../../src/core/model/GpgKey.cpp" line="110"/>
        <source>Undefined</source>
        <translation>未定義</translation>
    </message>
    <message>
        <location filename="../../../../src/core/model/GpgKey.cpp" line="112"/>
        <source>Never</source>
        <translation>從不</translation>
    </message>
    <message>
        <location filename="../../../../src/core/model/GpgKey.cpp" line="114"/>
        <source>Marginal</source>
        <translation>邊緣</translation>
    </message>
    <message>
        <location filename="../../../../src/core/model/GpgKey.cpp" line="116"/>
        <source>Full</source>
        <translation>完全</translation>
    </message>
    <message>
        <location filename="../../../../src/core/model/GpgKey.cpp" line="104"/>
        <location filename="../../../../src/core/model/GpgKey.cpp" line="118"/>
        <source>Ultimate</source>
        <translation>終極</translation>
    </message>
</context>
<context>
    <name>ProfileAccessor</name>
    <message>
        <location filename="../../../../src/core/profile/ProfileAccessor.cpp" line="135"/>
        <source>an ordinary folder on this disk</source>
        <translation>此磁碟上的一般資料夾</translation>
    </message>
    <message>
        <location filename="../../../../src/core/profile/ProtectedFsProfileAccessor.cpp" line="236"/>
        <source>memory only; not written to your disk in the normal course of things</source>
        <translation>僅限記憶體；正常情況下不會寫入您的磁碟</translation>
    </message>
    <message>
        <location filename="../../../../src/core/profile/ProtectedFsProfileAccessor.cpp" line="242"/>
        <source>an encrypted folder this session alone can read</source>
        <translation>僅本次工作階段可讀取的加密資料夾</translation>
    </message>
    <message>
        <location filename="../../../../src/core/profile/ProtectedFsProfileAccessor.cpp" line="246"/>
        <source>an ordinary temporary folder on this disk</source>
        <translation>此磁碟上的一般暫存資料夾</translation>
    </message>
</context>
<context>
    <name>ProfileSecureKeyManager</name>
    <message>
        <location filename="../../../../src/core/profile/ProfileSecureKeyManager.cpp" line="439"/>
        <source>this session&apos;s memory, and nowhere on this machine</source>
        <translation>僅存於本次對話的記憶體，絕不儲存於本機任何位置</translation>
    </message>
</context>
<context>
    <name>QCoreApplication</name>
    <message>
        <location filename="../../../../src/core/utils/IOUtils.cpp" line="247"/>
        <source>File Hash Information</source>
        <translation>檔案雜湊資訊</translation>
    </message>
    <message>
        <location filename="../../../../src/core/utils/IOUtils.cpp" line="221"/>
        <location filename="../../../../src/core/utils/IOUtils.cpp" line="264"/>
        <source>Filename</source>
        <translation>檔案名稱</translation>
    </message>
    <message>
        <location filename="../../../../src/core/utils/IOUtils.cpp" line="249"/>
        <location filename="../../../../src/core/utils/IOUtils.cpp" line="264"/>
        <source>: </source>
        <translation>：</translation>
    </message>
    <message>
        <location filename="../../../../src/core/utils/IOUtils.cpp" line="222"/>
        <location filename="../../../../src/core/utils/IOUtils.cpp" line="224"/>
        <source>File Size</source>
        <translation>檔案大小</translation>
    </message>
    <message>
        <location filename="../../../../src/core/utils/IOUtils.cpp" line="262"/>
        <source>Error: cannot read target file</source>
        <translation>錯誤：無法讀取目標檔案</translation>
    </message>
    <message>
        <location filename="../../../../src/core/utils/IOUtils.cpp" line="296"/>
        <source>target path doesn&apos;t exists</source>
        <translation>目標路徑不存在</translation>
    </message>
    <message>
        <location filename="../../../../src/core/utils/IOUtils.cpp" line="302"/>
        <source>do NOT have permission to write path</source>
        <translation>沒有寫入路徑的權限</translation>
    </message>
    <message>
        <location filename="../../../../src/core/utils/IOUtils.cpp" line="308"/>
        <source>do NOT have permission to read/write file</source>
        <translation>沒有讀取/寫入檔案的權限</translation>
    </message>
    <message>
        <location filename="../../../../src/core/utils/IOUtils.cpp" line="311"/>
        <source>Success</source>
        <translation>成功</translation>
    </message>
    <message>
        <source>Sync All Public Key</source>
        <translation type="vanished">同步所有公開金鑰</translation>
    </message>
    <message>
        <source>You have not checked any public keys that you want to synchronize, do you want to synchronize all local public keys from the key server?</source>
        <translation type="vanished">您尚未勾選任何想要同步的公開金鑰，是否要從金鑰伺服器同步所有本機公開金鑰？</translation>
    </message>
    <message>
        <source>Cannot Find GpgConf</source>
        <translation type="vanished">找不到 GpgConf</translation>
    </message>
    <message>
        <source>Cannot Find GnuPG</source>
        <translation type="vanished">找不到 GnuPG</translation>
    </message>
    <message>
        <source>Cannot get Infos from GpgConf</source>
        <translation type="vanished">無法從 GpgConf 取得資訊</translation>
    </message>
    <message>
        <location filename="../../../../src/core/GFCoreInit.cpp" line="559"/>
        <source>Basic Path Initiation Failed</source>
        <translation>基礎路徑初始化失敗</translation>
    </message>
    <message>
        <location filename="../../../../src/core/GFCoreInit.cpp" line="591"/>
        <location filename="../../../../src/core/GFCoreInit.cpp" line="680"/>
        <source>No Supported OpenPGP Engine Detected</source>
        <translation>未偵測到支援的 OpenPGP 引擎</translation>
    </message>
    <message>
        <location filename="../../../../src/core/GFCoreInit.cpp" line="636"/>
        <source>No valid Key Database</source>
        <translation>沒有有效的金鑰資料庫</translation>
    </message>
    <message>
        <location filename="../../../../src/core/GFCoreInit.cpp" line="717"/>
        <source>GpgME Default Context Initiation Failed</source>
        <translation>GpgME 預設上下文初始化失敗</translation>
    </message>
    <message>
        <location filename="../../../../src/core/GFCoreInit.cpp" line="739"/>
        <source>Gpg Default Key Database Initiation Failed</source>
        <translation>Gpg 預設金鑰資料庫初始化失敗</translation>
    </message>
    <message>
        <location filename="../../../../src/core/GFCoreInit.cpp" line="1061"/>
        <source>The key database &quot;%1&quot; was still in use, so its folder was not renamed. It keeps its previous name.</source>
        <translation>金鑰資料庫「%1」仍在使用中，因此其資料夾未被重新命名。它會保留先前的名稱。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/GFCoreInit.cpp" line="1079"/>
        <source>The folder of the key database &quot;%1&quot; could not be renamed. It keeps its previous name.</source>
        <translation>金鑰資料庫「%1」的資料夾無法重新命名。它會保留先前的名稱。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/GFCoreInit.cpp" line="1235"/>
        <source>The default key database &quot;%1&quot; could not be opened.</source>
        <translation>無法開啟預設金鑰資料庫「%1」。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/GFCoreInit.cpp" line="1245"/>
        <source>No key database could be opened.</source>
        <translation>無法開啟任何金鑰資料庫。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/GFCoreInit.cpp" line="1311"/>
        <source>This is a link to a folder elsewhere, not a key database folder.</source>
        <translation>這是指向別處資料夾的連結，並非金鑰資料庫資料夾。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/GFCoreInit.cpp" line="1315"/>
        <source>The folder is no longer there.</source>
        <translation>該資料夾已不存在。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/GFCoreInit.cpp" line="1325"/>
        <source>Only a folder directly inside the profile&apos;s key database folder can be deleted here.</source>
        <translation>此處只能刪除直接位於設定檔金鑰資料庫資料夾內的資料夾。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/GFCoreInit.cpp" line="1341"/>
        <source>The current configuration still refers to this folder.</source>
        <translation>目前設定仍參照此資料夾。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/GFCoreInit.cpp" line="1348"/>
        <source>The folder is still in use. Try again in a moment.</source>
        <translation>資料夾仍在使用中。請稍後再試。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/GFCoreInit.cpp" line="1364"/>
        <source>Some files in the folder could not be deleted, so it is still there with part of its contents. What is left may no longer be usable as a key database.</source>
        <translation>資料夾中有部分檔案無法刪除，因此它仍存在並保留部分內容。剩餘內容可能已無法作為金鑰資料庫使用。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/GpgFrontendUIInit.cpp" line="76"/>
        <source>Starting up...</source>
        <translation>正在啟動...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/GpgFrontendUIInit.cpp" line="78"/>
        <source>Checking the GnuPG environment...</source>
        <translation>正在檢查 GnuPG 環境...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/GpgFrontendUIInit.cpp" line="80"/>
        <source>Checking the rPGP engine...</source>
        <translation>正在檢查 rPGP 引擎...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/GpgFrontendUIInit.cpp" line="82"/>
        <source>Resolving GnuPG paths...</source>
        <translation>正在解析 GnuPG 路徑...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/GpgFrontendUIInit.cpp" line="84"/>
        <source>Preparing the OpenPGP backend engine...</source>
        <translation>正在準備 OpenPGP 後端引擎...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/GpgFrontendUIInit.cpp" line="86"/>
        <source>Building the default engine context...</source>
        <translation>正在建立預設引擎上下文...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/GpgFrontendUIInit.cpp" line="89"/>
        <source>Loading key databases...</source>
        <translation>正在載入金鑰資料庫...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/GpgFrontendUIInit.cpp" line="93"/>
        <source>Loading key database &quot;%1&quot;...</source>
        <translation>正在載入金鑰資料庫 &quot;%1&quot;...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/GpgFrontendUIInit.cpp" line="96"/>
        <source>Scanning modules...</source>
        <translation>正在掃描模組...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/GpgFrontendUIInit.cpp" line="98"/>
        <source>Verifying modules...</source>
        <translation>正在驗證模組...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/GpgFrontendUIInit.cpp" line="101"/>
        <source>Loading modules...</source>
        <translation>正在載入模組...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/GpgFrontendUIInit.cpp" line="102"/>
        <source>Loading module &quot;%1&quot;...</source>
        <translation>正在載入模組 &quot;%1&quot;...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/GpgFrontendUIInit.cpp" line="105"/>
        <source>Ready.</source>
        <translation>就緒。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/GpgFrontendUIInit.cpp" line="179"/>
        <source>Starting GpgFrontend</source>
        <translation>正在啟動 GpgFrontend</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/GpgFrontendUIInit.cpp" line="140"/>
        <source>Preparing OpenPGP Environment</source>
        <translation>正在準備 OpenPGP 環境</translation>
    </message>
    <message>
        <source>Loading...</source>
        <translation type="vanished">正在載入...</translation>
    </message>
    <message>
        <source>Loading essential information</source>
        <translation type="vanished">正在載入必要資訊</translation>
    </message>
    <message>
        <source>GpgFrontend is checking your OpenPGP environment and preparing the default engine. This may take a few seconds.</source>
        <translation type="vanished">GpgFrontend 正在檢查您的 OpenPGP 環境並準備預設引擎。這可能需要幾秒鐘。</translation>
    </message>
    <message>
        <source>Please keep this window open while the initialization is running.</source>
        <translation type="vanished">初始化執行期間，請保持此視窗開啟。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/GpgFrontendUIInit.cpp" line="237"/>
        <source>Cancel</source>
        <translation>取消</translation>
    </message>
    <message>
        <location filename="../../../../src/core/utils/GpgUtils.cpp" line="1278"/>
        <source>Built-in</source>
        <translation>內建</translation>
    </message>
    <message>
        <location filename="../../../../src/core/GFCoreInit.cpp" line="1363"/>
        <source>&quot;%1&quot; uses %2, which is not available. It was left as it is.</source>
        <translation>「%1」使用 %2，但該項無法使用，已保持原樣。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/GFCoreInit.cpp" line="1445"/>
        <source>GpgFrontend is closing. Try again later.</source>
        <translation>GpgFrontend 正在關閉，請稍後再試。</translation>
    </message>
</context>
<context>
    <name>QObject</name>
    <message>
        <location filename="../../../../src/GpgFrontend.cpp" line="154"/>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="279"/>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="303"/>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="232"/>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="643"/>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="795"/>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="862"/>
        <source>Cannot Open Profile</source>
        <translation>無法開啟設定檔</translation>
    </message>
    <message>
        <source>Program Self-Test Failed</source>
        <translation type="vanished">程式自我測試失敗</translation>
    </message>
    <message>
        <source>The application has detected an issue while verifying essential libraries and binaries that were digitally signed during the build. This means one or more files may have been altered or are being loaded from the wrong location. For security reasons, the program must now exit.</source>
        <translation type="vanished">應用程式在驗證建置時數位簽章的必要程式庫與二進位檔案時偵測到問題。這表示一個或多個檔案可能已被竄改，或是從錯誤的位置載入。基於安全考量，程式現在必須結束。</translation>
    </message>
    <message>
        <source>PIN Required</source>
        <translation type="vanished">需要 PIN 碼</translation>
    </message>
    <message>
        <source>High security mode is enabled.</source>
        <translation type="vanished">已啟用高安全性模式。</translation>
    </message>
    <message>
        <source>To unlock the application please enter your PIN.</source>
        <translation type="vanished">請輸入您的 PIN 碼以解鎖應用程式。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="396"/>
        <source>Save Key Failed</source>
        <translation>儲存金鑰失敗</translation>
    </message>
    <message>
        <source>Failed to save the secure key to disk at: %1</source>
        <translation type="vanished">無法將安全金鑰儲存至磁碟： %1</translation>
    </message>
    <message>
        <source>Please check your storage or try running as administrator.</source>
        <translation type="vanished">請檢查您的儲存空間或嘗試以管理員身分執行。</translation>
    </message>
    <message>
        <source>Time Rotation Secure Key Generation Failed</source>
        <translation type="vanished">時間輪替安全金鑰產生失敗</translation>
    </message>
    <message>
        <source>Failed to generate a salt; falling back to less-secure key.</source>
        <translation type="vanished">產生 Salt 失敗；正在退回使用安全性較低的金鑰。</translation>
    </message>
    <message>
        <source>Failed to derive time-rotated key; falling back to less-secure key.</source>
        <translation type="vanished">衍生時間輪替金鑰失敗；正在退回使用安全性較低的金鑰。</translation>
    </message>
    <message>
        <source>Encrypt Key Failed</source>
        <translation type="vanished">加密金鑰失敗</translation>
    </message>
    <message>
        <source>Failed to encrypt the secure key with your PIN. The key will not be saved to disk.</source>
        <translation type="vanished">使用您的 PIN 碼加密安全金鑰失敗。該金鑰將不會儲存至磁碟。</translation>
    </message>
    <message>
        <source>Failed to generate a secure application key using OpenSSL. A less secure fallback key will be used. Please check your system&apos;s cryptography support.</source>
        <translation type="vanished">使用 OpenSSL 產生應用程式安全金鑰失敗。將使用安全性較低的備用金鑰。請檢查您系統的密碼學支援。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="431"/>
        <source>Secure Key Generation Failed</source>
        <translation>安全金鑰產生失敗</translation>
    </message>
    <message>
        <source>Failed to compute key ID.</source>
        <translation type="vanished">無法計算金鑰 ID。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="397"/>
        <source>The application secure key could not be saved: %1</source>
        <translation>應用程式安全金鑰無法儲存：%1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="400"/>
        <source>Anything saved now would be unreadable after a restart, so the application will not continue. Please check your storage and permissions.</source>
        <translation>現在儲存的任何內容在重新啟動後都將無法讀取，因此應用程式將不會繼續。請檢查您的儲存空間和權限。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="410"/>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="419"/>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="439"/>
        <source>App Secure Key Error</source>
        <translation>應用程式安全金鑰錯誤</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="411"/>
        <source>Failed to decrypt the application secure key. The key file may be corrupted.</source>
        <translation>解密應用程式安全金鑰失敗。金鑰檔案可能已損毀。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="413"/>
        <source>Please clear the secure key and try again.</source>
        <translation>請清除安全金鑰後重試。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="420"/>
        <source>Failed to read the application secure key from disk at: %1</source>
        <translation>無法從磁碟讀取應用程式安全金鑰： %1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="424"/>
        <source>Please ensure the key file exists and is accessible, or try re-initializing the secure key.</source>
        <translation>請確保金鑰檔案存在且可存取，或嘗試重新初始化安全金鑰。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="432"/>
        <source>Failed to generate an application secure key.</source>
        <translation>產生應用程式安全金鑰失敗。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="433"/>
        <source>Please check your system&apos;s cryptography support.</source>
        <translation>請檢查您系統的密碼學支援。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="232"/>
        <source>Reset Secure Key</source>
        <translation>重設安全金鑰</translation>
    </message>
    <message>
        <source>The key file at %1 could not be removed.</source>
        <translation type="vanished">無法移除位於 %1 的金鑰檔案。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="459"/>
        <source>System Keychain Unavailable</source>
        <translation>系統鑰匙圈不可用</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="460"/>
        <source>The application key could not be protected using the system keychain, so it remains stored unprotected.</source>
        <translation>無法使用系統鑰匙圈保護應用程式金鑰，因此該金鑰仍以未受保護的方式儲存。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="463"/>
        <source>This setting has been turned off. You can turn it on again once a keychain is available.</source>
        <translation>此設定已關閉。當鑰匙圈可用時，您可以重新開啟。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="440"/>
        <source>The application secure key at %1 could not be read or rewritten.</source>
        <translation>位於 %1 的應用程式安全金鑰無法讀取或重寫。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="244"/>
        <source>Secure Key Missing</source>
        <translation>安全金鑰遺失</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="245"/>
        <source>The application key file is missing, but this profile still holds settings and data encrypted with it.</source>
        <translation>應用程式金鑰檔案遺失，但此設定檔仍保存著使用該金鑰加密的設定與資料。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="249"/>
        <source>This usually means the data folder was restored or copied without the key file.</source>
        <translation>這通常表示資料夾在還原或複製時沒有包含金鑰檔案。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="252"/>
        <source>You can quit, put the key file back from your backup, and start the application again. Creating a new key instead lets the application start, but everything it previously encrypted becomes permanently unreadable.</source>
        <translation>您可以結束應用程式，從備份中放回金鑰檔案，然後重新啟動應用程式。若改為建立新金鑰，應用程式雖可啟動，但先前加密的所有內容將永久無法讀取。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="256"/>
        <source>Expected key file: %1</source>
        <translation>預期的金鑰檔案：%1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="259"/>
        <source>Create New Key</source>
        <translation>建立新金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="296"/>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="443"/>
        <source>Please check your storage and permissions.</source>
        <translation>請檢查您的儲存空間和權限。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="208"/>
        <source>Secure Key Unavailable</source>
        <translation>安全金鑰不可用</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="164"/>
        <source>Process %1 on %2</source>
        <translation>處理程序 %1 於 %2</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="168"/>
        <source>Another process</source>
        <translation>另一個處理程序</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="175"/>
        <source>Held by</source>
        <translation>持有者</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="181"/>
        <source>Only do this if you are certain no other GpgFrontend window has this profile open. If one does, both copies will corrupt the profile&apos;s stored data.</source>
        <translation>僅在您確定沒有其他 GpgFrontend 視窗開啟此設定檔時才執行此操作。若有其他視窗開啟，兩份副本都會損壞設定檔儲存的資料。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="209"/>
        <source>The application key is protected by a secret kept in the system keychain, and that secret could not be read.</source>
        <translation>應用程式金鑰受系統鑰匙圈中保存的機密保護，但無法讀取該機密。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="213"/>
        <source>This usually means the keychain is locked, was reset, or this profile was copied from another computer or user account.</source>
        <translation>這通常表示鑰匙圈已鎖定、已重設，或此設定檔是從另一台電腦或使用者帳戶複製而來。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="217"/>
        <source>You can unlock the keychain and start the application again. Resetting the key instead lets the application start, but everything it previously encrypted becomes permanently unreadable.</source>
        <translation>您可以解鎖鑰匙圈並重新啟動應用程式。改為重設金鑰可讓應用程式啟動，但先前加密的所有內容將永久無法讀取。</translation>
    </message>
    <message>
        <source>Keychain backend: %1</source>
        <translation type="vanished">鑰匙圈後端：%1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="196"/>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="231"/>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="258"/>
        <source>Quit</source>
        <translation>離開</translation>
    </message>
    <message>
        <source>Everything the application has encrypted with the old key will be permanently unreadable.</source>
        <translation type="vanished">應用程式使用舊金鑰加密的所有內容將永久無法讀取。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="87"/>
        <source>Reset the secure key?</source>
        <translation>重設安全金鑰？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="60"/>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="76"/>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="84"/>
        <source>Reset to Default</source>
        <translation>重設為預設值</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="62"/>
        <source>Resetting removes the PIN and lets the application start, but everything it previously encrypted becomes permanently unreadable.</source>
        <translation>重設會移除 PIN 並讓應用程式啟動，但先前加密的所有內容將永久無法讀取。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="65"/>
        <source>Resetting lets the application start, but everything it previously encrypted becomes permanently unreadable.</source>
        <translation>重設可讓應用程式啟動，但先前加密的所有內容將永久無法讀取。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="70"/>
        <source>Only do this if you cannot recall the PIN. There is no other way to recover the key.</source>
        <translation>僅在您無法記起 PIN 時才執行此操作。沒有其他方法可以復原金鑰。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="72"/>
        <source>You can unlock the keychain and start the application again instead. That costs nothing and leaves the key intact.</source>
        <translation>您可以改為解鎖鑰匙圈並重新啟動應用程式。這不會花費任何成本，且金鑰保持完整。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="75"/>
        <source>Go Back</source>
        <translation>返回</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="85"/>
        <source>Everything the application has encrypted with the current key will be permanently unreadable.</source>
        <translation>應用程式使用目前金鑰加密的所有內容都將永久無法讀取。</translation>
    </message>
    <message>
        <source>Open Profile</source>
        <translation type="vanished">開啟設定檔</translation>
    </message>
    <message>
        <source>That passphrase did not open this file.</source>
        <translation type="vanished">該通關片語無法開啟此檔案。</translation>
    </message>
    <message>
        <source>Enter the passphrase that protects this file:</source>
        <translation type="vanished">請輸入保護此檔案的通關片語：</translation>
    </message>
    <message>
        <source>It is open in process %1 on %2.</source>
        <translation type="vanished">它已在 %2 上的程序 %1 中開啟。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="166"/>
        <source>this computer</source>
        <translation>這台電腦</translation>
    </message>
    <message>
        <source>Another process has it open.</source>
        <translation type="vanished">另一個程序已將其開啟。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="171"/>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="285"/>
        <source>Profile Is Already Open</source>
        <translation>設定檔已開啟</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="286"/>
        <source>This profile is already open in another window.</source>
        <translation>此設定檔已在另一個視窗中開啟。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="172"/>
        <source>Opening it twice would corrupt its stored data.</source>
        <translation>重複開啟會損壞其儲存的資料。</translation>
    </message>
    <message>
        <source>Profile: %1</source>
        <translation type="vanished">設定檔：%1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="197"/>
        <source>Force Unlock</source>
        <translation>強制解鎖</translation>
    </message>
    <message>
        <source>Only do this if you are certain no other GpgFrontend window has this profile open.</source>
        <translation type="vanished">僅在您確定沒有其他 GpgFrontend 視窗開啟此設定檔時才執行此操作。</translation>
    </message>
    <message>
        <source>If one does, both copies will corrupt the profile&apos;s stored data.</source>
        <translation type="vanished">如果有的話，兩個副本都會損壞設定檔的儲存資料。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="293"/>
        <source>Cannot Lock Profile</source>
        <translation>無法鎖定設定檔</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="294"/>
        <source>The lock file at %1 could not be created.</source>
        <translation>無法建立位於 %1 的鎖定檔。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="311"/>
        <source>This profile is set to open only in storage that is not left readable on this disk, and none is available here.</source>
        <translation>此設定檔設為僅在不會在此磁碟上留下可讀取資料的儲存空間中開啟，但目前此處無此類空間可用。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="316"/>
        <source>Change &apos;Profile package storage&apos; in Settings to allow an ordinary temporary folder.</source>
        <translation>請在設定中變更「設定檔套件儲存位置」，以允許使用一般暫存資料夾。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="320"/>
        <source>Cannot Open Profile Safely</source>
        <translation>無法安全開啟設定檔</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="327"/>
        <source>Not Enough Room</source>
        <translation>空間不足</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="328"/>
        <source>There was not enough room to unpack this profile.</source>
        <translation>沒有足夠的空間來解壓縮此設定檔。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="331"/>
        <source>Storage: %1</source>
        <translation>儲存空間：%1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="333"/>
        <source>The file itself is fine — free some space and try again.</source>
        <translation>檔案本身沒問題——請釋放部分空間後重試。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="340"/>
        <source>This Profile File Is Too Large</source>
        <translation>此設定檔檔案過大</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="341"/>
        <source>Opening a profile file needs to hold all of it in memory at once, and this one is bigger than this version can manage.</source>
        <translation>開啟設定檔檔案需一次性將其全部載入記憶體，而此檔案容量超過此版本所能處理的上限。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="347"/>
        <source>Size / limit: %1</source>
        <translation>大小／限制：%1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="349"/>
        <source>Nothing has been unpacked. This version cannot create a file this large either, so it was made somewhere else or has been damaged.</source>
        <translation>尚未解壓任何內容。此版本亦無法建立如此大的檔案，因此該檔案可能是在其他環境中建立或已損毀。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="356"/>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="128"/>
        <source>This File Has Been Altered</source>
        <translation>此檔案已被修改</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="363"/>
        <source>a newer version</source>
        <translation>較新的版本</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="367"/>
        <source>Profile Is Too New</source>
        <translation>設定檔版本過新</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="368"/>
        <source>Profile Cannot Be Opened</source>
        <translation>無法開啟設定檔</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="369"/>
        <source>This application data was last used by %1, which stores it in a format this version does not understand.</source>
        <translation>此應用程式資料上次由 %1 使用，該版本使用的儲存格式此版本無法理解。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="373"/>
        <source>Continuing would damage it. Please use %1 or later, or start this version with a different profile.</source>
        <translation>繼續操作將會導致損毀。請使用 %1 或更新版本，或使用不同的設定檔啟動此版本。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="383"/>
        <source>Profile Upgrade Failed</source>
        <translation>設定檔升級失敗</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="384"/>
        <source>Upgrading this profile stopped at step &apos;%1&apos;.</source>
        <translation>此設定檔的升級在步驟 &apos;%1&apos; 停止。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="387"/>
        <source>The profile is intact. Please report this.</source>
        <translation>設定檔完好無損。請回報此問題。</translation>
    </message>
    <message>
        <source>Continuing would damage it. Please use %1 or later, or start this version with a different data folder.</source>
        <translation type="vanished">繼續操作將會導致損毀。請使用 %1 或更新版本，或使用不同的資料資料夾啟動此版本。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="376"/>
        <source>Data folder: %1</source>
        <translation>資料資料夾：%1</translation>
    </message>
    <message>
        <source>The application secure key at %1 could not be read.</source>
        <translation type="vanished">位於 %1 的應用程式安全金鑰無法讀取。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="480"/>
        <source>Application Key Not Protected</source>
        <translation>應用程式金鑰未受保護</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="481"/>
        <source>A PIN is configured, but the application key on disk is not encrypted.</source>
        <translation>已設定 PIN，但磁碟上的應用程式金鑰未加密。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="484"/>
        <source>This can happen if a previous change was interrupted. The PIN setting has been turned off and the key is left as it is.</source>
        <translation>若先前的變更被中斷，可能會發生這種情況。PIN 設定已關閉，金鑰保持原樣。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="130"/>
        <source>That PIN did not unlock the application key. Please try again.</source>
        <translation>該 PIN 無法解鎖應用程式金鑰。請再試一次。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="133"/>
        <source>If you have forgotten your PIN, the application key and everything encrypted with it cannot be recovered.</source>
        <translation>如果您忘記了 PIN，應用程式金鑰以及用其加密的所有內容都將無法復原。</translation>
    </message>
    <message>
        <source>Failed to decrypt the application secure key. Your PIN may be incorrect, or the key file may be corrupted.Please clear the secure key and try again.</source>
        <translation type="vanished">解密應用程式安全金鑰失敗。您的 PIN 碼可能不正確，或者金鑰檔案可能已損毀。請清除安全金鑰後再試一次。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="81"/>
        <source>Key Database Path Too Long</source>
        <translation>金鑰資料庫路徑過長</translation>
    </message>
    <message>
        <source>This folder&apos;s path is too long for GnuPG&apos;s agent socket, so GnuPG could not start against it. Choose a folder with a shorter path.</source>
        <translation type="vanished">此資料夾的路徑對 GnuPG 的代理程式 socket 而言過長，因此 GnuPG 無法在此啟動。請選擇路徑較短的資料夾。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="82"/>
        <source>This folder&apos;s path is too long for GnuPG&apos;s agent socket, and no short enough link to it could be made, so GnuPG could not start against it. Choose a folder with a shorter path.</source>
        <translation>此資料夾的路徑對 GnuPG 的代理程式 socket 而言過長，且無法建立夠短的連結，因此 GnuPG 無法在此啟動。請選擇路徑較短的資料夾。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="100"/>
        <source>Active</source>
        <translation>已啟用</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="101"/>
        <source>Inactive</source>
        <translation>已停用</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="113"/>
        <source>GpgFrontend could not open this key database at the last start.</source>
        <translation>GpgFrontend 在上次啟動時無法開啟此金鑰資料庫。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="185"/>
        <source>ID</source>
        <translation>ID</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="186"/>
        <source>Role</source>
        <translation>角色</translation>
    </message>
    <message>
        <source>Channel</source>
        <translation type="vanished">通道</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleMeta.cpp" line="44"/>
        <source>N/A</source>
        <translation>不適用</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleMeta.cpp" line="53"/>
        <source>The signature shows this package was not altered after it was built. It does not show who built it: the key travels inside the package.</source>
        <translation>簽章顯示此套件在建立後未被變更，但無法顯示建立者是誰：金鑰隨附在套件內。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleMeta.cpp" line="69"/>
        <source>Verified by GpgFrontend</source>
        <translation>由 GpgFrontend 驗證</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleMeta.cpp" line="71"/>
        <source>Identifier</source>
        <translation>識別碼</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleMeta.cpp" line="75"/>
        <source>Version</source>
        <translation>版本</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleMeta.cpp" line="78"/>
        <location filename="../../../../src/ui/dialog/controller/ModuleMeta.cpp" line="83"/>
        <location filename="../../../../src/ui/dialog/controller/ModuleMeta.cpp" line="92"/>
        <source>Origin</source>
        <translation>來源</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleMeta.cpp" line="79"/>
        <source>Built into this application</source>
        <translation>內建於此應用程式</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleMeta.cpp" line="80"/>
        <source>Ships with GpgFrontend and is not loaded from disk.</source>
        <translation>隨附於 GpgFrontend，並非從磁碟載入。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleMeta.cpp" line="84"/>
        <source>Signed package</source>
        <translation>已簽署套件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleMeta.cpp" line="86"/>
        <source>Package</source>
        <translation>套件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleMeta.cpp" line="93"/>
        <source>Unsigned library</source>
        <translation>未簽署程式庫</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleMeta.cpp" line="94"/>
        <source>Loaded from a loose library, which nothing vouches for. Released builds ship signed packages only.</source>
        <translation>從未封裝的程式庫載入，沒有任何擔保。正式發行版僅隨附已簽署套件。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleMeta.cpp" line="111"/>
        <source>SDK ABI</source>
        <translation>SDK ABI</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleMeta.cpp" line="118"/>
        <source>Built for</source>
        <translation>建置目標</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleMeta.cpp" line="125"/>
        <source>Built against Qt</source>
        <translation>建置所用 Qt</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleMeta.cpp" line="129"/>
        <source>Capabilities</source>
        <translation>功能</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleMeta.cpp" line="135"/>
        <source>Digest</source>
        <translation>摘要</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleMeta.cpp" line="163"/>
        <source>Described by its package</source>
        <translation>由其套件描述</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleMeta.cpp" line="164"/>
        <source>Claimed by the module</source>
        <translation>由模組宣告</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleMeta.cpp" line="167"/>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="230"/>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageImportSummary.cpp" line="178"/>
        <location filename="../../../../src/ui/dialog/profile/ProfileCreateSummary.cpp" line="38"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="185"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="192"/>
        <source>Name</source>
        <translation>名稱</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleMeta.cpp" line="172"/>
        <source>Author</source>
        <translation>作者</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleMeta.cpp" line="177"/>
        <source>Description</source>
        <translation>描述</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="185"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="192"/>
        <source>Engine</source>
        <translation>引擎</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageImportSummary.cpp" line="51"/>
        <source>Files</source>
        <translation>檔案</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageImportSummary.cpp" line="53"/>
        <source>Unlock</source>
        <translation>解鎖</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageImportSummary.cpp" line="117"/>
        <source>Choose the key package to import.</source>
        <translation>選擇要匯入的金鑰套件。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageImportSummary.cpp" line="119"/>
        <source>The key package cannot be read. Make sure it is a regular file you can open.</source>
        <translation>無法讀取金鑰套件。請確認它是您可開啟的一般檔案。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageImportSummary.cpp" line="123"/>
        <source>This file is too large to be a key package.</source>
        <translation>此檔案過大，無法作為金鑰套件。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageImportSummary.cpp" line="125"/>
        <source>Choose the key file that came with the package.</source>
        <translation>選擇隨套件提供的金鑰檔案。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageImportSummary.cpp" line="127"/>
        <source>The key file cannot be read. Make sure it is a regular file you can open.</source>
        <translation>無法讀取金鑰檔案。請確認它是您可開啟的一般檔案。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageImportSummary.cpp" line="131"/>
        <source>This file is too large to be a key file.</source>
        <translation>此檔案過大，無法作為金鑰檔案。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageImportSummary.cpp" line="133"/>
        <source>The key package and the key file are the same file. Choose the key file that came with the package.</source>
        <translation>金鑰套件與金鑰檔案是同一個檔案。請選擇隨套件提供的金鑰檔案。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageImportSummary.cpp" line="137"/>
        <source>Enter the PIN that protects the key file.</source>
        <translation>輸入保護金鑰檔案的 PIN。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageImportSummary.cpp" line="139"/>
        <source>Tick at least one key to import.</source>
        <translation>請至少勾選一個要匯入的金鑰。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageImportSummary.cpp" line="149"/>
        <source>The PIN is wrong, or this key file belongs to another package. Check both and try again.</source>
        <translation>PIN 錯誤，或此金鑰檔案屬於其他套件。請檢查兩者後再試一次。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageImportSummary.cpp" line="154"/>
        <source>The key file opened, but it does not belong to this package. Choose the key file exported with it.</source>
        <translation>金鑰檔案已開啟，但不屬於此套件。請選擇與其一起匯出的金鑰檔案。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageImportSummary.cpp" line="159"/>
        <source>The key package could not be read.</source>
        <translation>無法讀取金鑰套件。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageImportSummary.cpp" line="162"/>
        <source>The key file could not be read.</source>
        <translation>無法讀取金鑰檔案。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageImportSummary.cpp" line="165"/>
        <source>None of the ticked keys could be read from the package.</source>
        <translation>無法從套件讀取任何已勾選的金鑰。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageImportSummary.cpp" line="170"/>
        <source>The package opened, but its keys could not be imported into this key database.</source>
        <translation>套件已開啟，但無法將其金鑰匯入此金鑰資料庫。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageImportSummary.cpp" line="174"/>
        <source>The key package could not be imported.</source>
        <translation>無法匯入金鑰套件。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageImportSummary.cpp" line="179"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="186"/>
        <source>Status</source>
        <translation>狀態</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageImportSummary.cpp" line="194"/>
        <source>New, with private key</source>
        <translation>新增，含私鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageImportSummary.cpp" line="195"/>
        <source>New</source>
        <translation>新增</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageImportSummary.cpp" line="197"/>
        <source>Adds the private key</source>
        <translation>新增私鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageImportSummary.cpp" line="201"/>
        <source>Already here</source>
        <translation>已存在</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageImportSummary.cpp" line="215"/>
        <source>The package holds 1 key; it is ticked.</source>
        <translation>套件包含 1 個金鑰；該金鑰已勾選。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageImportSummary.cpp" line="216"/>
        <source>The package holds 1 key; it is not ticked.</source>
        <translation>套件包含 1 個金鑰；該金鑰未勾選。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageImportSummary.cpp" line="220"/>
        <source>%1 of %2 keys ticked.</source>
        <translation>已勾選 %1 個，共 %2 個金鑰。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePage.cpp" line="66"/>
        <source>%1  ·  %2% used  ·  %3</source>
        <translation>%1  ·  已使用 %2%  ·  %3</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePage.cpp" line="72"/>
        <source>%1  ·  %2</source>
        <translation>%1  ·  %2</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="53"/>
        <source>%1 item(s)</source>
        <translation>%1 個項目</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="98"/>
        <source>Open Link</source>
        <translation>開啟連結</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="99"/>
        <source>Could not open a web browser on this system.

The link has been copied to your clipboard:
%1</source>
        <translation>無法在此系統上開啟網頁瀏覽器。

連結已複製到剪貼簿：
%1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="127"/>
        <source>Star GpgFrontend on GitHub</source>
        <translation>在 GitHub 上為 GpgFrontend 加星</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="134"/>
        <source>GpgFrontend is free and open source. A star helps more people discover it and keeps the project moving forward.</source>
        <translation>GpgFrontend 為免費開源軟體。您的加星能幫助更多人發現它，並推動專案持續發展。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/PassphraseStrength.cpp" line="76"/>
        <source>Very weak</source>
        <translation>非常弱</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/PassphraseStrength.cpp" line="79"/>
        <source>Weak</source>
        <translation>弱</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/PassphraseStrength.cpp" line="82"/>
        <source>Fair</source>
        <translation>普通</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/PassphraseStrength.cpp" line="85"/>
        <source>Good</source>
        <translation>良好</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/PassphraseStrength.cpp" line="87"/>
        <location filename="../../../../src/ui/function/SecurityDisplayNames.cpp" line="43"/>
        <source>Strong</source>
        <translation>強</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardCardConverter.cpp" line="158"/>
        <source>Fully Valid</source>
        <translation>完全有效</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardCardConverter.cpp" line="160"/>
        <source>Valid (with Issues)</source>
        <translation>有效（有問題）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardCardConverter.cpp" line="162"/>
        <source>Valid (Not Fully Trusted)</source>
        <translation>有效（未完全信任）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardCardConverter.cpp" line="164"/>
        <source>Invalid</source>
        <translation>無效</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardCardConverter.cpp" line="166"/>
        <source>Key Missing</source>
        <translation>金鑰遺失</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardCardConverter.cpp" line="168"/>
        <source>Key Revoked</source>
        <translation>金鑰已吊銷</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardCardConverter.cpp" line="170"/>
        <source>Signature Expired</source>
        <translation>簽章已過期</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardCardConverter.cpp" line="172"/>
        <source>Key Expired</source>
        <translation>金鑰已過期</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardCardConverter.cpp" line="174"/>
        <source>Verification Error</source>
        <translation>驗證錯誤</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardCardConverter.cpp" line="176"/>
        <source>Key Not Authorized</source>
        <translation>金鑰未獲授權</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardCardConverter.cpp" line="178"/>
        <location filename="../../../../src/ui/function/SecurityDisplayNames.cpp" line="47"/>
        <source>Unknown</source>
        <translation>未知</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardCardConverter.cpp" line="184"/>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="661"/>
        <source>Signer</source>
        <translation>簽署者</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardCardConverter.cpp" line="186"/>
        <location filename="../../../../src/ui/function/InfoBoardCardConverter.cpp" line="209"/>
        <location filename="../../../../src/ui/function/InfoBoardCardConverter.cpp" line="256"/>
        <source>Fingerprint</source>
        <translation>指紋</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="56"/>
        <source>1 key</source>
        <translation>1 個金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="56"/>
        <source>%1 keys</source>
        <translation>%1 個金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="64"/>
        <location filename="../../../../src/ui/dialog/profile/ProfileExportSummary.cpp" line="152"/>
        <source>Contents</source>
        <translation>內容</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="66"/>
        <source>Location</source>
        <translation>位置</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="180"/>
        <source>There are no keys to export.</source>
        <translation>沒有可匯出的金鑰。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="182"/>
        <source>Choose a PIN to protect the key file.</source>
        <translation>選擇 PIN 以保護金鑰檔案。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="184"/>
        <source>Choose where to save the key file.</source>
        <translation>選擇金鑰檔案的儲存位置。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="186"/>
        <source>Enter a package name. It cannot contain / \ : * ? &quot; &lt; &gt; | or end with a dot or a space.</source>
        <translation>輸入套件名稱。名稱不能包含 / \ : * ? &quot; &lt; &gt; |，也不能以句點或空格結尾。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="190"/>
        <source>Choose where to save the key package.</source>
        <translation>選擇金鑰套件的儲存位置。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="192"/>
        <source>This folder cannot be written to. Choose another.</source>
        <translation>無法寫入此資料夾。請選擇其他資料夾。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="194"/>
        <source>The key package and the key file would be the same file. Choose a different name or location for one of them.</source>
        <translation>金鑰套件與金鑰檔案會是同一個檔案。請為其中一個選擇不同的名稱或位置。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="205"/>
        <source>1 key selected</source>
        <translation>已選取 1 個金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="206"/>
        <source>%1 keys selected</source>
        <translation>已選取 %1 個金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="209"/>
        <source>%1, none with a private key.</source>
        <translation>%1，皆沒有私鑰。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="213"/>
        <source>%1, with its private key.</source>
        <translation>%1，包含其私鑰。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="214"/>
        <source>%1, all with a private key.</source>
        <translation>%1，全部都有私鑰。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="216"/>
        <source>%1, %2 with a private key.</source>
        <translation>%1，其中 %2 個有私鑰。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="224"/>
        <source>None of the selected keys has a private key, so only public keys can be exported.</source>
        <translation>選取的金鑰都沒有私鑰，因此只能匯出公鑰。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="230"/>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageImportSummary.cpp" line="178"/>
        <location filename="../../../../src/ui/function/InfoBoardCardConverter.cpp" line="189"/>
        <location filename="../../../../src/ui/function/InfoBoardCardConverter.cpp" line="212"/>
        <source>Key ID</source>
        <translation>金鑰 ID</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="230"/>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageImportSummary.cpp" line="178"/>
        <source>Email</source>
        <translation>電子郵件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="231"/>
        <source>Exported</source>
        <translation>已匯出</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="243"/>
        <source>Left out: no private key</source>
        <translation>未包含：沒有私鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="246"/>
        <source>Public and private</source>
        <translation>公鑰與私鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="248"/>
        <source>Public</source>
        <translation>公鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="266"/>
        <source>Private keys</source>
        <translation>私鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="268"/>
        <source>Not included</source>
        <translation>未包含</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="275"/>
        <source>Key file protected by your PIN</source>
        <translation>金鑰檔案受您的 PIN 保護</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="276"/>
        <source>Not set up yet</source>
        <translation>尚未設定</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="280"/>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="300"/>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageImportSummary.cpp" line="235"/>
        <source>Key package</source>
        <translation>金鑰套件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="281"/>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="288"/>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageImportSummary.cpp" line="228"/>
        <source>Not chosen yet</source>
        <translation>尚未選擇</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="286"/>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="303"/>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageImportSummary.cpp" line="236"/>
        <source>Key file</source>
        <translation>金鑰檔案</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="305"/>
        <source>Needed with the PIN to import the package.</source>
        <translation>匯入套件時需與 PIN 一起使用。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="311"/>
        <source>The keys are encrypted with a random 256-character passphrase (XChaCha20-Poly1305). That passphrase is sealed with your PIN (Argon2id) and written to the key file. Importing needs the package, the key file and the PIN.</source>
        <translation>金鑰會以隨機的 256 字元通關片語（XChaCha20-Poly1305）加密。該通關片語會以您的 PIN（Argon2id）封存並寫入金鑰檔案。匯入時需要套件、金鑰檔案與 PIN。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardCardConverter.cpp" line="196"/>
        <location filename="../../../../src/ui/function/InfoBoardCardConverter.cpp" line="216"/>
        <source>Algorithm</source>
        <translation>演算法</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardCardConverter.cpp" line="199"/>
        <source>Signed</source>
        <translation>已簽署</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardCardConverter.cpp" line="207"/>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="657"/>
        <source>Recipient</source>
        <translation>收件者</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardCardConverter.cpp" line="215"/>
        <source>Primary Key Algorithm</source>
        <translation>主金鑰演算法</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardCardConverter.cpp" line="231"/>
        <source>Signature · %1</source>
        <translation>簽章 · %1</translation>
    </message>
    <message>
        <source>Input Material Hash</source>
        <translation type="vanished">輸入資料雜湊</translation>
    </message>
    <message>
        <source>SHA-256</source>
        <translation type="vanished">SHA-256</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardCardConverter.cpp" line="244"/>
        <source>Signature Created</source>
        <translation>簽章建立時間</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardCardConverter.cpp" line="247"/>
        <source>Mode</source>
        <translation>模式</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardCardConverter.cpp" line="254"/>
        <source>Invalid Signer</source>
        <translation>無效簽署者</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardCardConverter.cpp" line="258"/>
        <source>Reason</source>
        <translation>原因</translation>
    </message>
    <message>
        <source>Decrypt</source>
        <translation type="vanished">解密</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardCardConverter.cpp" line="273"/>
        <source>Message Metadata</source>
        <translation>訊息中繼資料</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="140"/>
        <source>Open a Profile File</source>
        <translation>開啟設定檔檔案</translation>
    </message>
    <message>
        <source>This file is protected by a passphrase. Enter it to read what is inside.</source>
        <translation type="vanished">此檔案受通關片語保護。請輸入以讀取內容。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="143"/>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="224"/>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="661"/>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="673"/>
        <source>Open</source>
        <translation>開啟</translation>
    </message>
    <message>
        <source>Nothing in this file can be read until the passphrase opens it.</source>
        <translation type="vanished">在通關片語開啟此檔案之前，無法讀取任何內容。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="154"/>
        <source>Protect This Profile File</source>
        <translation>保護此設定檔</translation>
    </message>
    <message>
        <source>This is the passphrase the file will be sealed with from now on. If you enter a different one, the old one will no longer open it.</source>
        <translation type="vanished">這是從現在起用來封存此檔案的通關片語。若輸入不同的通關片語，舊的將無法再開啟它。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileExportSummary.cpp" line="156"/>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="157"/>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="201"/>
        <source>Save</source>
        <translation>儲存</translation>
    </message>
    <message>
        <source>Keep this passphrase. The file cannot be opened without it.</source>
        <translation type="vanished">請妥善保管此通關片語。沒有它，檔案無法開啟。</translation>
    </message>
    <message>
        <source>If you lose this passphrase, this file can never be opened again. There is no recovery.</source>
        <translation type="vanished">若遺失此通關片語，此檔案將永遠無法再次開啟。無法復原。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleMeta.cpp" line="100"/>
        <location filename="../../../../src/ui/dialog/profile/ProfileExportSummary.cpp" line="243"/>
        <location filename="../../../../src/ui/dialog/profile/ProfilePackageMeta.cpp" line="54"/>
        <location filename="../../../../src/ui/dialog/profile/ProfilePackageMeta.cpp" line="120"/>
        <location filename="../../../../src/ui/function/InfoBoardCardConverter.cpp" line="276"/>
        <source>File</source>
        <translation>檔案</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileExportSummary.cpp" line="246"/>
        <location filename="../../../../src/ui/dialog/profile/ProfilePackageMeta.cpp" line="57"/>
        <location filename="../../../../src/ui/dialog/profile/ProfilePackageMeta.cpp" line="123"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="186"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="193"/>
        <source>Folder</source>
        <translation>資料夾</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileExportSummary.cpp" line="213"/>
        <location filename="../../../../src/ui/dialog/profile/ProfileExportSummary.cpp" line="251"/>
        <location filename="../../../../src/ui/dialog/profile/ProfilePackageMeta.cpp" line="65"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="192"/>
        <source>Size</source>
        <translation>大小</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfilePackageMeta.cpp" line="66"/>
        <source>Modified</source>
        <translation>修改時間</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="68"/>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="274"/>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="368"/>
        <location filename="../../../../src/ui/dialog/profile/ProfileExportSummary.cpp" line="154"/>
        <location filename="../../../../src/ui/dialog/profile/ProfileExportSummary.cpp" line="223"/>
        <location filename="../../../../src/ui/dialog/profile/ProfilePackageMeta.cpp" line="80"/>
        <source>Protection</source>
        <translation>保護</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfilePackageMeta.cpp" line="81"/>
        <source>Not sealed</source>
        <translation>未密封</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfilePackageMeta.cpp" line="82"/>
        <source>Anyone holding this file can read what is in it.</source>
        <translation>任何持有此檔案的人都能讀取其中的內容。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfilePackageMeta.cpp" line="89"/>
        <source>Created</source>
        <translation>建立時間</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfilePackageMeta.cpp" line="96"/>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="190"/>
        <source>Written by</source>
        <translation>撰寫者</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfilePackageMeta.cpp" line="98"/>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="191"/>
        <source>GpgFrontend %1</source>
        <translation>GpgFrontend %1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfilePackageMeta.cpp" line="99"/>
        <source>GpgFrontend %1 (development build)</source>
        <translation>GpgFrontend %1（開發版）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfilePackageMeta.cpp" line="109"/>
        <source>From the file&apos;s header (unverified)</source>
        <translation>來自檔案標頭（未驗證）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfilePackageMeta.cpp" line="133"/>
        <source>Free space</source>
        <translation>可用空間</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="142"/>
        <source>Enter the passphrase that opens this file.</source>
        <translation>輸入開啟此檔案的通關片語。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="156"/>
        <source>Choose the passphrase this file will be sealed with.</source>
        <translation>選擇用來封存此檔案的通關片語。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="161"/>
        <source>A different passphrase replaces the old one, which will no longer open this file.</source>
        <translation>不同的通關片語會取代舊的，舊的將無法再開啟此檔案。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="164"/>
        <source>If you lose this passphrase, this file can never be opened again.</source>
        <translation>若遺失此通關片語，此檔案將永遠無法再次開啟。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="40"/>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="340"/>
        <source>Identity</source>
        <translation>身分</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="42"/>
        <source>Key Type</source>
        <translation>金鑰類型</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="44"/>
        <source>Validity &amp; Protection</source>
        <translation>有效性與保護</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="46"/>
        <source>Review</source>
        <translation>檢閱</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="48"/>
        <source>Key Details</source>
        <translation>金鑰詳細資訊</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="78"/>
        <location filename="../../../../src/ui/function/UidPattern.cpp" line="219"/>
        <source>Must not contain &apos;(&apos;, &apos;)&apos;, &apos;&lt;&apos;, &apos;&gt;&apos; or control characters.</source>
        <translation>不得包含 &apos;(&apos;, &apos;)&apos;、&apos;&lt;&apos;, &apos;&gt;&apos; 或控制字元。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="83"/>
        <source>A name is required.</source>
        <translation>必須提供名稱。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="90"/>
        <source>This is not a valid email address.</source>
        <translation>這不是有效的電子郵件地址。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="148"/>
        <source>Modern</source>
        <translation>新增</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="150"/>
        <source>Compatibility</source>
        <translation>刪除</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="152"/>
        <source>Hybrid encryption</source>
        <translation>混合加密</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="160"/>
        <source>Small, fast keys for signing and encryption, understood by all current OpenPGP software.</source>
        <translation>小巧、快速的金鑰，用於簽署與加密，所有現行 OpenPGP 軟體皆能辨識。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="164"/>
        <source>For older systems and software that accept only RSA. Larger and slower to use.</source>
        <translation>適用於僅接受 RSA 的舊系統與軟體。金鑰較大且使用較慢。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="171"/>
        <source>Encryption to you is also protected against future quantum computers; signatures still use Ed25519. Only recent software with ML-KEM support can encrypt to this key.</source>
        <translation>傳送給您的加密內容也能抵禦未來的量子電腦；簽章仍使用 Ed25519。只有支援 ML-KEM 的最新軟體才能加密至此金鑰。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="184"/>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="267"/>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="310"/>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="359"/>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="371"/>
        <source>None</source>
        <translation>無</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="265"/>
        <source>%1, the primary key</source>
        <translation>%1，主金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="273"/>
        <source>Primary key %1, subkey %2</source>
        <translation>主金鑰 %1，子金鑰 %2</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="306"/>
        <source>Certify</source>
        <translation>認證</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="307"/>
        <source>Sign</source>
        <translation>簽署</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="309"/>
        <source>Authenticate</source>
        <translation>驗證</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="341"/>
        <source>User ID</source>
        <translation>使用者 ID</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="343"/>
        <source>Key</source>
        <translation>金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="345"/>
        <location filename="../../../../src/ui/function/KeyGenProfile.cpp" line="371"/>
        <source>Custom</source>
        <translation>自訂</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="346"/>
        <source>Primary key</source>
        <translation>主金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="348"/>
        <source>Primary key usage</source>
        <translation>主金鑰用途</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="349"/>
        <source>Primary key expires</source>
        <translation>主金鑰到期</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="353"/>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="359"/>
        <source>Subkey</source>
        <translation>子金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="355"/>
        <source>Subkey usage</source>
        <translation>子金鑰用途</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="356"/>
        <source>Subkey expires</source>
        <translation>子金鑰到期</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="363"/>
        <source>Key format</source>
        <translation>金鑰格式</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="364"/>
        <source>v6 (Modern)</source>
        <translation>v6（現代）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="365"/>
        <source>v4 (Compatible)</source>
        <translation>v4（相容）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="370"/>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="169"/>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="170"/>
        <source>Passphrase</source>
        <translation>通關片語</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="372"/>
        <source>Asked for when generating</source>
        <translation>產生時詢問</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="375"/>
        <source>Anyone who obtains the secret key file can use it without a passphrase.</source>
        <translation>任何取得私鑰檔案的人，無需通關片語即可使用。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="171"/>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="210"/>
        <source>Repeat</source>
        <translation>重複</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="172"/>
        <source>Show passphrase</source>
        <translation>顯示通關片語</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="173"/>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="212"/>
        <source>Strength</source>
        <translation>強度</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="176"/>
        <source>The passphrase must be at least %1 characters.</source>
        <translation>通關片語必須至少 %1 個字元。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="177"/>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="217"/>
        <source>The two entries do not match.</source>
        <translation>兩次輸入不一致。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="194"/>
        <source>Import Key Package</source>
        <translation>匯入金鑰套件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="195"/>
        <source>Enter the PIN that opens this key file.</source>
        <translation>請輸入可開啟此金鑰檔案的 PIN。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="198"/>
        <source>Protect This Key Package</source>
        <translation>保護此金鑰套件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="200"/>
        <source>Choose the PIN that will seal the package&apos;s key file.</source>
        <translation>請選擇用來封存套件金鑰檔案的 PIN。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="203"/>
        <source>Use at least %1 characters.</source>
        <translation>請至少使用 %1 個字元。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="204"/>
        <source>If you lose this PIN, the key package can never be opened again.</source>
        <translation>若遺失此 PIN，金鑰套件將永遠無法再次開啟。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="208"/>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="209"/>
        <source>PIN</source>
        <translation>PIN</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="211"/>
        <source>Show PIN</source>
        <translation>顯示 PIN</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="213"/>
        <source>Generate a strong PIN</source>
        <translation>產生高強度 PIN</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="216"/>
        <source>The PIN must be at least %1 characters.</source>
        <translation>PIN 長度至少須為 %1 個字元。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardCardConverter.cpp" line="277"/>
        <source>Cipher</source>
        <translation>加密演算法</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardCardConverter.cpp" line="278"/>
        <source>MIME</source>
        <translation>MIME</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardCardConverter.cpp" line="279"/>
        <source>Yes</source>
        <translation>是</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardCardConverter.cpp" line="280"/>
        <source>No</source>
        <translation>否</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardCardConverter.cpp" line="281"/>
        <source>Integrity</source>
        <translation>完整性</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardCardConverter.cpp" line="283"/>
        <source>Protected</source>
        <translation>已保護</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardCardConverter.cpp" line="284"/>
        <source>Not Protected (unsafe)</source>
        <translation>未保護（不安全）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="308"/>
        <source>Encrypt</source>
        <translation>加密</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardCardConverter.cpp" line="292"/>
        <source>Encryption Recipient</source>
        <translation>加密收件者</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardCardConverter.cpp" line="303"/>
        <source>Decryption Recipient</source>
        <translation>解密收件者</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenerateHelper.cpp" line="228"/>
        <source>ECC</source>
        <translation>ECC</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenerateHelper.cpp" line="235"/>
        <source>Post-Quantum</source>
        <translation>後量子</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenerateHelper.cpp" line="315"/>
        <source>Generating</source>
        <translation>產生中</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenerateHelper.cpp" line="321"/>
        <source>Error</source>
        <translation>錯誤</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenerateHelper.cpp" line="322"/>
        <source>Unknown error occurred</source>
        <translation>發生未知錯誤</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenerateHelper.cpp" line="342"/>
        <source>The key for %1 was generated.</source>
        <translation>%1 的金鑰已產生。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenerateHelper.cpp" line="346"/>
        <source>Fingerprint: %1</source>
        <translation>指紋：%1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenerateHelper.cpp" line="350"/>
        <source>Key Generated</source>
        <translation>金鑰已產生</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenerateHelper.cpp" line="374"/>
        <source>The default key generation profile cannot be generated in this key database. Choose another one in Settings, under Key Generation.</source>
        <translation>此金鑰資料庫無法產生預設金鑰產生設定檔。請在「設定」的「金鑰產生」中選擇其他設定檔。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenerateHelper.cpp" line="378"/>
        <source>The user ID pattern in Settings, under Key Generation, does not make a valid user ID.</source>
        <translation>「設定」中「金鑰產生」下的使用者 ID 模式無法構成有效的使用者 ID。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenerateHelper.cpp" line="385"/>
        <source>Quick Generate Key</source>
        <translation>快速產生金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenerateHelper.cpp" line="387"/>
        <source>Do you want to generate the key step by step instead?</source>
        <translation>您要改為逐步產生金鑰嗎？</translation>
    </message>
    <message>
        <location filename="../../../../src/core/profile/ProfileSecureKeyManager.cpp" line="550"/>
        <source>The secure key could not be encrypted, so it was not saved to disk.</source>
        <translation>安全金鑰無法加密，因此未儲存到磁碟。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/SecurityDisplayNames.cpp" line="39"/>
        <source>Standard</source>
        <translation>標準</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/SecurityDisplayNames.cpp" line="41"/>
        <source>Enhanced</source>
        <translation>增強</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/SecurityDisplayNames.cpp" line="45"/>
        <source>Maximum</source>
        <translation>最大</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/SecurityDisplayNames.cpp" line="54"/>
        <source>System keychain</source>
        <translation>系統鑰匙圈</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/SecurityDisplayNames.cpp" line="56"/>
        <source>PIN at startup</source>
        <translation>啟動時 PIN</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/SecurityDisplayNames.cpp" line="60"/>
        <source>No extra protection</source>
        <translation>無額外保護</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePathBar.cpp" line="90"/>
        <source>Home</source>
        <translation>首頁</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="96"/>
        <source>The new window could not be started.</source>
        <translation>無法啟動新視窗。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="104"/>
        <source>Name This Profile</source>
        <translation>命名此設定檔</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="105"/>
        <source>What should this profile be called on this computer?</source>
        <translation>在此電腦上應如何稱呼此設定檔？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="129"/>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="149"/>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="167"/>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="176"/>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="705"/>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="727"/>
        <source>Cannot Import Profile</source>
        <translation>無法匯入設定檔</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="150"/>
        <source>This profile was made by a newer version of GpgFrontend (%1).</source>
        <translation>此設定檔由較新版本的 GpgFrontend (%1) 建立。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="344"/>
        <location filename="../../../../src/ui/dialog/profile/ProfileExportSummary.cpp" line="211"/>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="174"/>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="188"/>
        <source>Profile</source>
        <translation>設定檔</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="194"/>
        <source>Workspace files</source>
        <translation>工作區檔案</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="267"/>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="196"/>
        <source>Included</source>
        <translation>包含</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="197"/>
        <source>None in the file</source>
        <translation>檔案中無任何項目</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="263"/>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageImportSummary.cpp" line="55"/>
        <location filename="../../../../src/ui/dialog/profile/ProfileCreateSummary.cpp" line="40"/>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="206"/>
        <source>Keys</source>
        <translation>金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="209"/>
        <source>&quot;%1&quot; is unavailable</source>
        <translation>「%1」無法使用。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="211"/>
        <source>It pointed at keys kept outside the profile, which do not travel. Point it somewhere on this computer to use it.</source>
        <translation>它指向設定檔外部持有的金鑰，這些金鑰無法隨之遷移。請在此電腦上為其指定路徑以使用。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="219"/>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="786"/>
        <source>&quot;%1&quot; is ready.</source>
        <translation>「%1」已就緒。</translation>
    </message>
    <message>
        <source>The file did not carry any workspace files.</source>
        <translation type="vanished">檔案未包含任何工作區檔案。</translation>
    </message>
    <message>
        <source>&quot;%1&quot; pointed at keys kept outside the profile, which do not travel. It will show as unavailable until you point it somewhere on this computer.</source>
        <translation type="vanished">「%1」指向設定檔外部持有的金鑰，這些金鑰無法隨之遷移。在您於此電腦上重新指定路徑前，它將顯示為無法使用。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="218"/>
        <source>Profile Imported</source>
        <translation>設定檔已匯入</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="221"/>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="787"/>
        <source>Open it now? It opens in a new window.</source>
        <translation>要立即開啟嗎？它會在新視窗中開啟。</translation>
    </message>
    <message>
        <source>made %1</source>
        <translation type="vanished">建立於 %1</translation>
    </message>
    <message>
        <source>by GpgFrontend %1</source>
        <translation type="vanished">由 GpgFrontend %1 製作</translation>
    </message>
    <message>
        <source>by a development build of GpgFrontend %1</source>
        <translation type="vanished">由 GpgFrontend %1 的開發版本製作</translation>
    </message>
    <message>
        <source>The file says it was %1.</source>
        <translation type="vanished">檔案聲稱它是 %1。</translation>
    </message>
    <message>
        <source>That comes from the file&apos;s unencrypted header, which anyone holding the file can change. Nothing is confirmed until the passphrase opens it.</source>
        <translation type="vanished">這來自檔案未加密的標頭，任何持有檔案的人都可以更改。在通關片語開啟它之前，沒有任何內容得到確認。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="225"/>
        <source>Not Now</source>
        <translation>暫不</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="272"/>
        <source>GpgFrontend Profile File</source>
        <translation>GpgFrontend 設定檔檔案</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyDatabaseDisplayNames.cpp" line="95"/>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="347"/>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="364"/>
        <source>Default</source>
        <translation>預設</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="349"/>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="366"/>
        <source>Portable</source>
        <translation>可攜式</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="351"/>
        <source>From a package</source>
        <translation>從套件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="353"/>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="368"/>
        <source>Temporary</source>
        <translation>臨時</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="355"/>
        <source>Local</source>
        <translation>本機</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="410"/>
        <source>This file is no longer there:</source>
        <translation>此檔案已不存在：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="419"/>
        <source>This window is already using that profile.</source>
        <translation>此視窗已在使用該設定檔。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="429"/>
        <source>There is no profile called &quot;%1&quot;.</source>
        <translation>沒有名為「%1」的設定檔。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="448"/>
        <source>&quot;%1&quot; is open in another window (process %2 on %3).</source>
        <translation>「%1」已在另一個視窗中開啟（處理程序 %2，位於 %3）。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="453"/>
        <source>&quot;%1&quot; is open in another window.</source>
        <translation>「%1」已在另一個視窗中開啟。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="485"/>
        <source>Save Changes?</source>
        <translation>儲存變更？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="486"/>
        <source>This profile was opened from a file. It is not kept on this computer, and the copy it is running from is about to be deleted.</source>
        <translation>此設定檔是從檔案開啟的。它未保存在這台電腦上，且其執行所在的副本即將被刪除。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="491"/>
        <source>Anything you changed is lost unless it is written back into that file.</source>
        <translation>除非將變更寫回該檔案，否則您所做的任何變更都會遺失。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="496"/>
        <source>Save Changes</source>
        <translation>儲存變更</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="498"/>
        <source>Discard</source>
        <translation>捨棄</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="499"/>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="676"/>
        <source>Cancel</source>
        <translation>取消</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="813"/>
        <source>Destroy Temporary Profile?</source>
        <translation>要銷毀臨時設定檔嗎？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="815"/>
        <source>Everything in this temporary profile will be destroyed: its keys, settings and files.</source>
        <translation>此臨時設定檔中的所有內容都會被銷毀：包括其金鑰、設定與檔案。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="818"/>
        <source>To keep it, choose Cancel and use Profiles &gt; Export This Profile first.</source>
        <translation>若要保留，請選擇「取消」，並先使用「設定檔 &gt; 匯出此設定檔」。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="821"/>
        <source>Destroy and Close</source>
        <translation>銷毀並關閉</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="836"/>
        <source>Restart Not Possible</source>
        <translation>無法重新啟動</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="838"/>
        <source>These changes need GpgFrontend to restart, and restarting would destroy this temporary profile.</source>
        <translation>這些變更需要重新啟動 GpgFrontend，而重新啟動會銷毀此臨時設定檔。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="842"/>
        <source>They can&apos;t be applied in a temporary profile.</source>
        <translation>它們無法在臨時設定檔中套用。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="843"/>
        <source>Pages with changes that need this: %1.

Undo those changes, or choose Cancel to discard everything you changed in this dialog.</source>
        <translation>含有需要此操作之變更的頁面：%1。

請復原那些變更，或選擇「取消」以捨棄您在此對話框中做的所有變更。</translation>
    </message>
    <message>
        <source>Enter the passphrase to protect this file with:</source>
        <translation type="vanished">輸入保護此檔案的通關片語：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="585"/>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="607"/>
        <source>Cannot Save Changes</source>
        <translation>無法儲存變更</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="586"/>
        <source>The application key is not available, so the profile could not be packed.</source>
        <translation>應用程式金鑰不可用，因此無法打包設定檔。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="594"/>
        <source>Saving Profile</source>
        <translation>正在儲存設定檔</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="650"/>
        <source>&quot;%1&quot; is a profile file. Choose what to do with it.</source>
        <translation>「%1」是設定檔檔案。請選擇要如何處理。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="660"/>
        <source>What happens next</source>
        <translation>接下來會發生什麼</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="662"/>
        <source>Work in the file itself</source>
        <translation>直接在檔案中作業</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="663"/>
        <source>Nothing is kept on this computer. What you change is written back into the file.</source>
        <translation>不會在此電腦上保留任何內容。您所做的變更會寫回檔案中。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="667"/>
        <source>Copy it into a profile kept here</source>
        <translation>複製到本機的設定檔中</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="668"/>
        <source>The copy lives on this computer from then on, and the file is not used again.</source>
        <translation>此副本從此存在於此電腦上，且不再使用該檔案。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="688"/>
        <source>Import Profile File</source>
        <translation>匯入設定檔</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="728"/>
        <source>A temporary folder could not be made.</source>
        <translation>無法建立暫存資料夾。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="735"/>
        <source>Reading Profile</source>
        <translation>正在讀取設定檔</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="759"/>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="775"/>
        <source>Cannot Create Profile</source>
        <translation>無法建立設定檔</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="168"/>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="760"/>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="776"/>
        <source>The profile could not be created.</source>
        <translation>無法建立設定檔。</translation>
    </message>
    <message>
        <source>It is sealed with a passphrase, which is asked for once you choose.</source>
        <translation type="vanished">它已用通關片語密封，一旦您選擇就會要求輸入。</translation>
    </message>
    <message>
        <source>It is not sealed with a passphrase: anyone holding it can read what is in it.</source>
        <translation type="vanished">它未用通關片語密封：任何持有它的人都可以讀取其中的內容。</translation>
    </message>
    <message>
        <source>Open it to work in it directly and leave it a file, with nothing kept on this computer. Import it to copy it into a profile kept here, after which the file is not used again.</source>
        <translation type="vanished">開啟它以直接在其中工作並保持為檔案，不在此電腦上保留任何內容。匯入它以將其複製到保存在此處的設定檔中，之後不再使用該檔案。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="649"/>
        <source>Open Profile File</source>
        <translation>開啟設定檔</translation>
    </message>
    <message>
        <source>&quot;%1&quot; is a profile file.</source>
        <translation type="vanished">「%1」是一個設定檔。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="196"/>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="666"/>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="675"/>
        <source>Import</source>
        <translation>匯入</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="785"/>
        <source>Profile Created</source>
        <translation>設定檔已建立</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/AppKeyPinDialog.cpp" line="158"/>
        <source>That passphrase did not open this file. Try again.</source>
        <translation>該通關片語無法開啟此檔案。請再試一次。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileCreateSummary.cpp" line="42"/>
        <location filename="../../../../src/ui/dialog/profile/ProfileExportSummary.cpp" line="46"/>
        <source>Settings</source>
        <translation>設定</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileCreateSummary.cpp" line="72"/>
        <source>Starts empty. Its keys are exported with the profile as one file.</source>
        <translation>初始為空。其金鑰會與設定檔一起匯出為單一檔案。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileCreateSummary.cpp" line="80"/>
        <source>Your existing keys in the GnuPG home directory, shared with other programs. Not carried in a profile file.</source>
        <translation>您在 GnuPG 家目錄中既有的金鑰，與其他程式共用。不會包含於設定檔中。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileCreateSummary.cpp" line="83"/>
        <source>Shared with the other profiles on this computer that use it. Not carried in a profile file.</source>
        <translation>與此電腦上使用它的其他設定檔共用。不會包含於設定檔中。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileExportSummary.cpp" line="50"/>
        <source>Saved state, key groups and categories</source>
        <translation>已儲存的狀態、金鑰群組與分類</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileExportSummary.cpp" line="58"/>
        <source>This profile&apos;s own key</source>
        <translation>此設定檔自己的金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileExportSummary.cpp" line="62"/>
        <source>Keys stored inside this profile</source>
        <translation>儲存在此設定檔內的金鑰</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileExportSummary.cpp" line="65"/>
        <source>My workspace files</source>
        <translation>我的工作區檔案</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileExportSummary.cpp" line="143"/>
        <source>Encrypted with XChaCha20-Poly1305, using a key derived from your passphrase with Argon2id. The system keychain is not used, so the file opens on any computer.</source>
        <translation>以 XChaCha20-Poly1305 加密，金鑰由您的通關片語經 Argon2id 衍生。不使用系統鑰匙圈，因此此檔案可在任何電腦上開啟。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileExportSummary.cpp" line="181"/>
        <source>Settings, keys, this profile&apos;s own key and workspace files, %1 before compression.</source>
        <translation>設定、金鑰、此設定檔自身的金鑰與工作區檔案，壓縮前為 %1。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileExportSummary.cpp" line="183"/>
        <source>Settings, keys and this profile&apos;s own key, %1 before compression.</source>
        <translation>設定、金鑰與此設定檔自身的金鑰，壓縮前為 %1。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileExportSummary.cpp" line="200"/>
        <source>Include workspace files (%1)</source>
        <translation>包含工作區檔案 (%1)</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileExportSummary.cpp" line="203"/>
        <source>No workspace files to include</source>
        <translation>沒有可包含的工作區檔案</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileExportSummary.cpp" line="215"/>
        <source>%1, including workspace files</source>
        <translation>%1，包含工作區檔案</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileExportSummary.cpp" line="218"/>
        <source>Before compression.</source>
        <translation>壓縮前。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileExportSummary.cpp" line="225"/>
        <source>Encrypted with your passphrase</source>
        <translation>已用您的通關片語加密</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileExportSummary.cpp" line="226"/>
        <source>No passphrase chosen yet</source>
        <translation>尚未選擇通關片語</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileExportSummary.cpp" line="236"/>
        <source>%1 free on this drive</source>
        <translation>此磁碟機上有 %1 可用空間</translation>
    </message>
    <message>
        <source>Writes %1: keys, settings and workspace files, about %2 before compression.</source>
        <translation type="vanished">寫入 %1：金鑰、設定與工作區檔案，壓縮前約 %2。</translation>
    </message>
    <message>
        <source>Writes %1: keys and settings, about %2 before compression.</source>
        <translation type="vanished">寫入 %1：金鑰與設定，壓縮前約 %2。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileExportSummary.cpp" line="124"/>
        <source>Total</source>
        <translation>總計</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileExportSummary.cpp" line="133"/>
        <source>Never included: logs, modules, and keys kept elsewhere.</source>
        <translation>絕不包含：日誌、模組，以及存放在他處的金鑰。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileExportSummary.cpp" line="135"/>
        <source>Keys kept outside this profile, such as the system GnuPG keyring, stay where they are.</source>
        <translation>存放在此設定檔之外的金鑰（例如系統 GnuPG 金鑰環）會留在原處。</translation>
    </message>
    <message>
        <source>Key derivation</source>
        <translation type="vanished">金鑰衍生</translation>
    </message>
    <message>
        <source>Argon2id, from your passphrase</source>
        <translation type="vanished">Argon2id，由您的通關片語產生</translation>
    </message>
    <message>
        <source>Keychain</source>
        <translation type="vanished">鑰匙圈</translation>
    </message>
    <message>
        <source>Not used: the file has to open on another computer</source>
        <translation type="vanished">不使用：此檔案必須在另一台電腦上開啟。</translation>
    </message>
    <message>
        <source>Anyone who gets this file can read your keys and everything in the profile, and can change it before you import it.</source>
        <translation type="vanished">任何取得此檔案的人都能讀取您的金鑰及設定檔中的所有內容，並可在您匯入前對其進行修改。</translation>
    </message>
    <message>
        <source>Anyone who gets this file can read your keys, everything in the profile, and your workspace files — including anything you meant to encrypt but had not yet.</source>
        <translation type="vanished">任何取得此檔案的人都能讀取您的金鑰、設定檔中的所有內容，以及您的工作區檔案——包括您打算加密但尚未加密的任何內容。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileExportSummary.cpp" line="101"/>
        <source>There may not be room for this where you are saving it. The file is compressed as it is written, so it may still fit.</source>
        <translation>您儲存的位置可能空間不足。檔案在寫入時會被壓縮，因此或許仍可容納。</translation>
    </message>
    <message>
        <source>A passphrase-protected file holding your keys, settings and workspace files — about %1 before compression — will be written to %2.</source>
        <translation type="vanished">一個受通關片語保護的檔案，內含您的金鑰、設定與工作區檔案——壓縮前約 %1——將寫入至 %2。</translation>
    </message>
    <message>
        <source>A passphrase-protected file holding your keys and settings — about %1 before compression — will be written to %2.</source>
        <translation type="vanished">一個受通關片語保護的檔案，內含您的金鑰與設定——壓縮前約 %1——將寫入至 %2。</translation>
    </message>
    <message>
        <source>An unprotected file holding your keys, settings and workspace files — about %1 before compression — will be written to %2.</source>
        <translation type="vanished">未受保護的檔案包含您的金鑰、設定及工作區檔案 — 壓縮前約 %1 — 將寫入至 %2。</translation>
    </message>
    <message>
        <source>An unprotected file holding your keys and settings — about %1 before compression — will be written to %2.</source>
        <translation type="vanished">未受保護的檔案包含您的金鑰及設定 — 壓縮前約 %1 — 將寫入至 %2。</translation>
    </message>
    <message>
        <source>This profile&apos;s own default key database</source>
        <translation type="vanished">此設定檔自己的預設金鑰資料庫</translation>
    </message>
    <message>
        <source>This computer&apos;s default key database</source>
        <translation type="vanished">此電腦的預設金鑰資料庫</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyDatabaseDisplayNames.cpp" line="45"/>
        <source>This profile&apos;s own built-in key database</source>
        <translation>此設定檔自身的內建金鑰資料庫</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyDatabaseDisplayNames.cpp" line="46"/>
        <source>This computer&apos;s built-in key database</source>
        <translation>此電腦的內建金鑰資料庫</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyDatabaseDisplayNames.cpp" line="48"/>
        <source>Kept inside your profile</source>
        <translation>儲存在您的設定檔內</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyDatabaseDisplayNames.cpp" line="50"/>
        <source>On this computer only</source>
        <translation>僅限本機</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyDatabaseDisplayNames.cpp" line="86"/>
        <source>Uses keys in the GnuPG home directory.</source>
        <translation>使用 GnuPG 家目錄中的金鑰。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyDatabaseDisplayNames.cpp" line="87"/>
        <source>Uses the rPGP key database at this location.</source>
        <translation>使用此位置的 rPGP 金鑰資料庫。</translation>
    </message>
    <message>
        <source>Channel %1</source>
        <translation type="vanished">通道 %1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/MetaListPanel.cpp" line="81"/>
        <source>These come from the file&apos;s unencrypted header, which anyone holding the file can change.</source>
        <translation>這些來自檔案未加密的標頭，任何持有該檔案的人都可以變更。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/module/ModuleManager.cpp" line="173"/>
        <source>The module claims the ID %1, which belongs to a module that comes with GpgFrontend.</source>
        <translation>此模組宣稱 ID %1，但該 ID 屬於 GpgFrontend 隨附的模組。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/module/ModuleManager.cpp" line="204"/>
        <source>External modules are not supported on macOS: the system only loads code signed with this application&apos;s own Team ID.</source>
        <translation>macOS 不支援外部模組：系統只會載入以這個應用程式自身 Team ID 簽署的程式碼。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/module/ModuleManager.cpp" line="219"/>
        <source>Waiting for you to trust the publisher key that signed it.</source>
        <translation>等待您信任簽署該項目的發布者金鑰。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/module/ModuleManager.cpp" line="222"/>
        <source>Waiting for you to enable it.</source>
        <translation>等待您啟用它。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/module/ModuleManager.cpp" line="249"/>
        <source>The module declares the ID %1 but is in a directory named %2 instead of %3.</source>
        <translation>此模組宣告 ID 為 %1，但所在的目錄名稱為 %2，而非 %3。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/module/ModuleManager.cpp" line="323"/>
        <source>This is not a module package.</source>
        <translation>這不是模組套件。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyDatabaseRefresh.cpp" line="202"/>
        <source>Key databases updated.</source>
        <translation>金鑰資料庫已更新。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyDatabaseRefresh.cpp" line="208"/>
        <source>These key databases could not be opened: %1</source>
        <translation>無法開啟這些金鑰資料庫：%1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyDatabaseRefresh.cpp" line="212"/>
        <source>The key databases in use are unchanged.</source>
        <translation>使用中的金鑰資料庫未變更。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyDatabaseRefresh.cpp" line="216"/>
        <source>Key databases updated, with problems.</source>
        <translation>金鑰資料庫已更新，但發生問題。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyDatabaseRefresh.cpp" line="217"/>
        <source>Key database changes were not applied.</source>
        <translation>金鑰資料庫變更未套用。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyDatabaseRefresh.cpp" line="220"/>
        <source>Key Database Changes</source>
        <translation>金鑰資料庫變更</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyDatabaseRefresh.cpp" line="253"/>
        <source>%1 (key database no longer available)</source>
        <translation>%1（金鑰資料庫已無法使用）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyDatabaseRefresh.cpp" line="281"/>
        <source>Applying key database changes...</source>
        <translation>正在套用金鑰資料庫變更...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyDatabaseRefresh.cpp" line="289"/>
        <source>Applying Key Database Changes</source>
        <translation>正在套用金鑰資料庫變更</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="87"/>
        <source>Default: used when an operation does not explicitly select a key database.</source>
        <translation>預設：當操作未明確指定金鑰資料庫時使用。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="109"/>
        <source>ID %1</source>
        <translation>ID %1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileListSummary.cpp" line="49"/>
        <source>This window</source>
        <translation>此視窗</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileListSummary.cpp" line="52"/>
        <source>Not created yet</source>
        <translation>尚未建立</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileListSummary.cpp" line="55"/>
        <source>Open in another window</source>
        <translation>在另一個視窗中開啟</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="315"/>
        <location filename="../../../../src/ui/dialog/profile/ProfileListSummary.cpp" line="71"/>
        <location filename="../../../../src/ui/function/KeyGenProfile.cpp" line="453"/>
        <source>Never</source>
        <translation>永不</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="88"/>
        <source>8 random letters and digits, the same in every field</source>
        <translation>8 個隨機字母與數字，每個欄位皆相同</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="89"/>
        <source>the first N of them, from 4 to 32</source>
        <translation>其中前 N 個，範圍為 4 到 32</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="90"/>
        <source>a random domain label</source>
        <translation>隨機網域標籤</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="91"/>
        <source>test, example or invalid</source>
        <translation>測試、無效</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="92"/>
        <source>today, as yyyyMMdd</source>
        <translation>今天，格式為 yyyyMMdd</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="94"/>
        <source>the date and time in any Qt format, e.g. yyyy-MM-dd or yyMMdd-HHmm</source>
        <translation>任何 Qt 格式的日期與時間，例如 yyyy-MM-dd 或 yyMMdd-HHmm</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="96"/>
        <source>the time of day, as HHmmss</source>
        <translation>一天中的時間，格式為 HHmmss</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="97"/>
        <source>seconds since 1970 (Unix time)</source>
        <translation>自 1970 年起的秒數（Unix 時間）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="98"/>
        <source>the same, in milliseconds</source>
        <translation>同上，以毫秒為單位</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="99"/>
        <source>a literal brace</source>
        <translation>字面大括號</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenProfile.cpp" line="390"/>
        <source>Give the profile a name.</source>
        <translation>為設定檔命名。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenProfile.cpp" line="392"/>
        <source>The name can be at most %1 characters long.</source>
        <translation>名稱長度最多為 %1 個字元。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenProfile.cpp" line="395"/>
        <source>&quot;Custom&quot; names the choice you have not saved; choose another name.</source>
        <translation>「自訂」代表您尚未儲存的選擇；請選擇其他名稱。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenProfile.cpp" line="399"/>
        <source>Another profile already has this name.</source>
        <translation>另一個設定檔已使用此名稱。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenProfile.cpp" line="463"/>
        <source>1 year</source>
        <translation>1 年</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenProfile.cpp" line="463"/>
        <source>%1 years</source>
        <translation>%1 年</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenProfile.cpp" line="465"/>
        <source>1 month</source>
        <translation>1 個月</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenProfile.cpp" line="465"/>
        <source>%1 months</source>
        <translation>%1 個月</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenProfile.cpp" line="467"/>
        <location filename="../../../../src/ui/function/KeyGenProfile.cpp" line="470"/>
        <source>1 day</source>
        <translation>1 天</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenProfile.cpp" line="467"/>
        <location filename="../../../../src/ui/function/KeyGenProfile.cpp" line="471"/>
        <source>%1 days</source>
        <translation>%1 天</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/UidPattern.cpp" line="210"/>
        <source>Unknown placeholder. Use {token}, {token:N}, {domain}, {tld}, {date}, {date:FORMAT}, {time}, {timestamp} or {timestamp:ms}.</source>
        <translation>未知的預留位置。請使用 {token}、{token:N}、{domain}、{tld}、{date}、{date:FORMAT}、{time}、{timestamp} 或 {timestamp:ms}。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/UidPattern.cpp" line="214"/>
        <source>A brace is not closed. Write {{ or }} for a literal brace.</source>
        <translation>大括號未閉合。若要表示字面大括號，請寫 {{ 或 }}。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/UidPattern.cpp" line="217"/>
        <source>The name must not be empty.</source>
        <translation>名稱不能為空。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/UidPattern.cpp" line="222"/>
        <source>This does not make a valid email address.</source>
        <translation>這無法構成有效的電子郵件地址。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="117"/>
        <source>This key database uses %1, which is not available. It was left as it is.</source>
        <translation>此金鑰資料庫使用 %1，但目前無法使用。已保持原狀。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardCardConverter.cpp" line="173"/>
        <source>Valid</source>
        <translation>有效</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenerateHelper.cpp" line="333"/>
        <source>Subkey Not Added</source>
        <translation>子金鑰未新增</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenerateHelper.cpp" line="334"/>
        <source>The key was created, but its subkey could not be added (%1). The key is in your keyring: add a subkey to it from its details, or delete it.</source>
        <translation>金鑰已建立，但無法新增其子金鑰（%1）。該金鑰已在您的金鑰環中：請從其詳細資料為它新增子金鑰，或將其刪除。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyDatabaseRefresh.cpp" line="225"/>
        <source>Your key database settings were put back to match the key databases in use.</source>
        <translation>您的金鑰資料庫設定已還原，以符合目前使用的金鑰資料庫。</translation>
    </message>
</context>
<context>
    <name>QWizardPage</name>
    <message>
        <source>A simple, privacy-focused OpenPGP tool for text, files, and keys.</source>
        <translation type="vanished">一款簡潔且注重隱私的 OpenPGP 工具，用於文字、檔案與金鑰。</translation>
    </message>
</context>
</TS>
