<?xml version="1.0" encoding="utf-8"?>
<!DOCTYPE TS>
<TS version="2.1" language="zh_CN">
<context>
    <name>GpgFrontend</name>
    <message>
        <location filename="../../../../src/core/utils/GpgUtils.cpp" line="1579"/>
        <source>OK</source>
        <translation>确定</translation>
    </message>
    <message>
        <location filename="../../../../src/core/utils/GpgUtils.cpp" line="1581"/>
        <source>Expiring Soon</source>
        <translation>即将过期</translation>
    </message>
    <message>
        <location filename="../../../../src/core/utils/GpgUtils.cpp" line="1583"/>
        <source>Expired</source>
        <translation>已过期</translation>
    </message>
    <message>
        <location filename="../../../../src/core/utils/GpgUtils.cpp" line="1585"/>
        <source>Revoked</source>
        <translation>已吊销</translation>
    </message>
    <message>
        <location filename="../../../../src/core/utils/GpgUtils.cpp" line="1587"/>
        <source>Disabled</source>
        <translation>已禁用</translation>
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
        <translation>失败</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgDecryptResultAnalyse.cpp" line="52"/>
        <source>Detail</source>
        <translation>详情</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgDecryptResultAnalyse.cpp" line="57"/>
        <source>Unsupported Algo</source>
        <translation>不被支持的算法</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgDecryptResultAnalyse.cpp" line="80"/>
        <source>Cipher Warning</source>
        <translation>加密算法警告</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgDecryptResultAnalyse.cpp" line="88"/>
        <source>General State</source>
        <translation>总览</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgDecryptResultAnalyse.cpp" line="95"/>
        <source>File Name</source>
        <translation>文件名称</translation>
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
        <translation>消息完整性保护</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgDecryptResultAnalyse.cpp" line="106"/>
        <source>Symmetric Encryption Algorithm</source>
        <translation>对称加密算法</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgDecryptResultAnalyse.cpp" line="113"/>
        <source>Recipient(s)</source>
        <translation>接收者</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgDecryptResultAnalyse.cpp" line="120"/>
        <source>Recipient</source>
        <translation>接收者</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgDecryptResultAnalyse.cpp" line="135"/>
        <source>Decrypted successfully. The original filename is &quot;%1&quot;.</source>
        <translation>解密成功。原始文件名称“%1”。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgDecryptResultAnalyse.cpp" line="138"/>
        <source>The message has been decrypted successfully and is now readable.</source>
        <translation>消息已成功解密，现在可读。</translation>
    </message>
    <message>
        <source>Decrypted, but message integrity protection is absent. This may be a legacy message that cannot detect tampering.</source>
        <translation type="vanished">已解密，但缺少消息完整性保护。这可能是旧版消息，无法检测篡改。</translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/core/function/result_analyse/GpgDecryptResultAnalyse.cpp" line="148"/>
        <source>Decrypted, but %n recipient key(s) could not be found in your keyring.</source>
        <translation>
            <numerusform>已解密，但您的密钥环中未找到 %n 个接收者密钥。</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgDecryptResultAnalyse.cpp" line="151"/>
        <source>Decrypted with warnings. Please review the details.</source>
        <translation>已解密，但存在警告。请查看详细信息。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgDecryptResultAnalyse.cpp" line="154"/>
        <source>The output was withheld: this message has no integrity protection, so tampering with it cannot be detected. It may be a legacy message.</source>
        <translation>已扣留输出：此消息没有完整性保护，无法检测其是否被篡改。它可能是旧式消息。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgDecryptResultAnalyse.cpp" line="160"/>
        <source>Decryption failed: %1.</source>
        <translation>解密失败：%1。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgDecryptResultAnalyse.cpp" line="187"/>
        <source>&lt;unknown&gt;</source>
        <translation>&lt;unknown&gt;</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgDecryptResultAnalyse.cpp" line="195"/>
        <source>Key ID</source>
        <translation>密钥 ID</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgDecryptResultAnalyse.cpp" line="199"/>
        <source>Subkey</source>
        <translation>子密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgDecryptResultAnalyse.cpp" line="200"/>
        <source>Primary Key</source>
        <translation>主密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgDecryptResultAnalyse.cpp" line="206"/>
        <source>Public Key Algo</source>
        <translation>公钥算法</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgDecryptResultAnalyse.cpp" line="208"/>
        <source>Status</source>
        <translation>状态</translation>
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
        <translation>失败</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgEncryptResultAnalyse.cpp" line="51"/>
        <source>Detail</source>
        <translation>详情</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgEncryptResultAnalyse.cpp" line="69"/>
        <source>Invalid Recipients</source>
        <translation>无效的接收者</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgEncryptResultAnalyse.cpp" line="74"/>
        <source>Recipients</source>
        <translation>接收者</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgEncryptResultAnalyse.cpp" line="76"/>
        <source>Fingerprint</source>
        <translation>指纹</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgEncryptResultAnalyse.cpp" line="77"/>
        <source>Reason</source>
        <translation>原因</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgEncryptResultAnalyse.cpp" line="90"/>
        <source>Encrypted with warnings. Some recipients could not be added. Please review the invalid recipient list.</source>
        <translation>加密时出现警告。部分接收者未能添加，请检查无效接收者列表。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgEncryptResultAnalyse.cpp" line="92"/>
        <source>Your data has been encrypted. Only the intended recipients can decrypt and read it.</source>
        <translation>您的数据已加密。仅预期的接收者可解密并查看。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgEncryptResultAnalyse.cpp" line="97"/>
        <source>Encryption failed: %1.</source>
        <translation>加密失败：%1。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GpgOperaHelper.cpp" line="341"/>
        <source>Your data has been encrypted with a passphrase. Anyone who has the passphrase can decrypt and read it.</source>
        <translation>您的数据已使用口令加密。任何拥有该口令的人都可以解密并查看。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::GpgKeyTableModel</name>
    <message>
        <source>Select</source>
        <translation type="vanished">选择</translation>
    </message>
    <message>
        <location filename="../../../../src/core/model/GpgKeyTableModel.cpp" line="43"/>
        <source>Type</source>
        <translation>类型</translation>
    </message>
    <message>
        <location filename="../../../../src/core/model/GpgKeyTableModel.cpp" line="43"/>
        <source>Name</source>
        <translation>名称</translation>
    </message>
    <message>
        <location filename="../../../../src/core/model/GpgKeyTableModel.cpp" line="44"/>
        <source>Email Address</source>
        <translation>电子邮件地址</translation>
    </message>
    <message>
        <location filename="../../../../src/core/model/GpgKeyTableModel.cpp" line="44"/>
        <location filename="../../../../src/core/model/GpgKeyTableModel.cpp" line="247"/>
        <source>Usage</source>
        <translation>用法</translation>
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
        <translation>密钥 ID</translation>
    </message>
    <message>
        <location filename="../../../../src/core/model/GpgKeyTableModel.cpp" line="45"/>
        <source>Create Date</source>
        <translation>创建时间</translation>
    </message>
    <message>
        <location filename="../../../../src/core/model/GpgKeyTableModel.cpp" line="45"/>
        <source>Expire Date</source>
        <translation>到期日期</translation>
    </message>
    <message>
        <location filename="../../../../src/core/model/GpgKeyTableModel.cpp" line="46"/>
        <source>Algorithm</source>
        <translation>算法</translation>
    </message>
    <message>
        <location filename="../../../../src/core/model/GpgKeyTableModel.cpp" line="46"/>
        <source>Subkey(s)</source>
        <translation>子密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/core/model/GpgKeyTableModel.cpp" line="46"/>
        <location filename="../../../../src/core/model/GpgKeyTableModel.cpp" line="249"/>
        <source>Comment</source>
        <translation>注释</translation>
    </message>
    <message>
        <location filename="../../../../src/core/model/GpgKeyTableModel.cpp" line="47"/>
        <source>Status</source>
        <translation>状态</translation>
    </message>
    <message>
        <location filename="../../../../src/core/model/GpgKeyTableModel.cpp" line="108"/>
        <location filename="../../../../src/core/model/GpgKeyTableModel.cpp" line="168"/>
        <source>Never</source>
        <translation>从不</translation>
    </message>
    <message>
        <location filename="../../../../src/core/model/GpgKeyTableModel.cpp" line="245"/>
        <source>ID</source>
        <translation>ID</translation>
    </message>
    <message>
        <location filename="../../../../src/core/model/GpgKeyTableModel.cpp" line="246"/>
        <source>Algo</source>
        <translation>算法</translation>
    </message>
    <message>
        <location filename="../../../../src/core/model/GpgKeyTableModel.cpp" line="250"/>
        <source>No Comment</source>
        <translation>无注释</translation>
    </message>
    <message>
        <location filename="../../../../src/core/model/GpgKeyTableModel.cpp" line="256"/>
        <source>SubKeys (up to 8):</source>
        <translation>子密钥（最多 8 个）：</translation>
    </message>
    <message>
        <location filename="../../../../src/core/model/GpgKeyTableModel.cpp" line="262"/>
        <source>ID: %1 | Algo: %2 | Usage: %3</source>
        <translation>ID: %1 | 算法: %2 | 用法: %3</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::GpgKeyTreeModel</name>
    <message>
        <location filename="../../../../src/core/model/GpgKeyTreeModel.cpp" line="56"/>
        <source>Select</source>
        <translation>选择</translation>
    </message>
    <message>
        <location filename="../../../../src/core/model/GpgKeyTreeModel.cpp" line="57"/>
        <source>Type</source>
        <translation>类型</translation>
    </message>
    <message>
        <location filename="../../../../src/core/model/GpgKeyTreeModel.cpp" line="58"/>
        <source>Identity</source>
        <translation>身份</translation>
    </message>
    <message>
        <location filename="../../../../src/core/model/GpgKeyTreeModel.cpp" line="59"/>
        <source>Key ID</source>
        <translation>密钥 ID</translation>
    </message>
    <message>
        <location filename="../../../../src/core/model/GpgKeyTreeModel.cpp" line="60"/>
        <source>Usage</source>
        <translation>用途</translation>
    </message>
    <message>
        <location filename="../../../../src/core/model/GpgKeyTreeModel.cpp" line="61"/>
        <source>Algorithm</source>
        <translation>算法</translation>
    </message>
    <message>
        <location filename="../../../../src/core/model/GpgKeyTreeModel.cpp" line="62"/>
        <source>Create Date</source>
        <translation>创建时间</translation>
    </message>
    <message>
        <location filename="../../../../src/core/model/GpgKeyTreeModel.cpp" line="336"/>
        <source>(already shown above)</source>
        <translation>过期时间</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::GpgSignResultAnalyse</name>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgSignResultAnalyse.cpp" line="47"/>
        <source>Sign Operation</source>
        <translation>签名操作</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgSignResultAnalyse.cpp" line="50"/>
        <source>Success</source>
        <translation>成功</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgSignResultAnalyse.cpp" line="52"/>
        <source>Failed</source>
        <translation>失败</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgSignResultAnalyse.cpp" line="55"/>
        <source>Detail</source>
        <translation>详情</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgSignResultAnalyse.cpp" line="66"/>
        <source>New Signature</source>
        <translation>新签名</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgSignResultAnalyse.cpp" line="69"/>
        <source>Sign Mode</source>
        <translation>签名模式</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgSignResultAnalyse.cpp" line="89"/>
        <location filename="../../../../src/core/function/result_analyse/GpgSignResultAnalyse.cpp" line="103"/>
        <source>Signed By</source>
        <translation>签署者</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgSignResultAnalyse.cpp" line="93"/>
        <location filename="../../../../src/core/function/result_analyse/GpgSignResultAnalyse.cpp" line="96"/>
        <source>Key ID</source>
        <translation>密钥 ID</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgSignResultAnalyse.cpp" line="94"/>
        <source>Subkey</source>
        <translation>子密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgSignResultAnalyse.cpp" line="97"/>
        <source>Primary Key</source>
        <translation>主密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgSignResultAnalyse.cpp" line="99"/>
        <source>Key Create Date</source>
        <translation>密钥创建时间</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgSignResultAnalyse.cpp" line="104"/>
        <source>&lt;unknown&gt;</source>
        <translation>&lt;未知&gt;</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgSignResultAnalyse.cpp" line="111"/>
        <location filename="../../../../src/core/function/result_analyse/GpgSignResultAnalyse.cpp" line="115"/>
        <source>Sign Date</source>
        <translation>签署日期</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgSignResultAnalyse.cpp" line="137"/>
        <source>Signer</source>
        <translation>签署人</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgSignResultAnalyse.cpp" line="156"/>
        <source>Signed by %1. Recipients can verify this data came from you and was not altered.</source>
        <translation>由 %1 签名。接收者可验证此数据源自您且未被篡改。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgSignResultAnalyse.cpp" line="158"/>
        <source>, </source>
        <translation>，</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgSignResultAnalyse.cpp" line="161"/>
        <source>A digital signature has been created. Recipients can verify this data came from you and was not altered.</source>
        <translation>已创建数字签名。接收者可验证此数据源自您且未被篡改。</translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/core/function/result_analyse/GpgSignResultAnalyse.cpp" line="167"/>
        <source>Signing completed, but %n signer(s) could not be used. Please review the details.</source>
        <translation>
            <numerusform>签名已完成，但 %n 个签署人无法使用。请查看详细信息。</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgSignResultAnalyse.cpp" line="172"/>
        <source>Signing completed with warnings. Please review the details.</source>
        <translation>签名已完成，但存在警告。请查看详细信息。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgSignResultAnalyse.cpp" line="177"/>
        <source>Signing failed: %1.</source>
        <translation>签名失败：%1。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgSignResultAnalyse.cpp" line="107"/>
        <source>Public Key Algo</source>
        <translation>公钥算法</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgOpResultInfo.cpp" line="61"/>
        <source>Sign</source>
        <translation>签名</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgSignResultAnalyse.cpp" line="109"/>
        <source>Hash Algo</source>
        <translation>哈希算法</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgSignResultAnalyse.cpp" line="111"/>
        <source>UTC</source>
        <translation>协调世界时</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgSignResultAnalyse.cpp" line="115"/>
        <source>Localized</source>
        <translation>本地化</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgSignResultAnalyse.cpp" line="131"/>
        <source>Invalid Signers</source>
        <translation>无效签署人</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgSignResultAnalyse.cpp" line="103"/>
        <location filename="../../../../src/core/function/result_analyse/GpgSignResultAnalyse.cpp" line="139"/>
        <source>Fingerprint</source>
        <translation>指纹</translation>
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
        <translation>验证操作</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="48"/>
        <source>Success</source>
        <translation>成功</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="50"/>
        <source>Failed</source>
        <translation>失败</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="63"/>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="68"/>
        <source>Signed On</source>
        <translation>签署于</translation>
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
        <translation>本地时间</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="74"/>
        <source>Signatures List</source>
        <translation>签名列表</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="81"/>
        <source>Signature [%1]:</source>
        <translation>签名 [%1]:</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="82"/>
        <source>Status</source>
        <translation>状态</translation>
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
        <translation>指纹</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="423"/>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="461"/>
        <source>&lt;unknown&gt;</source>
        <translation>&lt;未知&gt;</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="429"/>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="432"/>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="469"/>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="472"/>
        <source>Sign Date</source>
        <translation>签署日期</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="143"/>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="450"/>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="453"/>
        <source>Key ID</source>
        <translation>密钥 ID</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgOpResultInfo.cpp" line="65"/>
        <source>Verify</source>
        <translation>验证</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="53"/>
        <source>Detail</source>
        <translation>详情</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="85"/>
        <source>Invalid Signature</source>
        <translation>无效签名</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="87"/>
        <source>This signature could not be verified</source>
        <translation>此签名无法被验证</translation>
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
        <translation>有效但存在问题</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="106"/>
        <source>Valid but Not Fully Trusted</source>
        <translation>有效但不完全受信任</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="112"/>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="291"/>
        <source>Signature has expired</source>
        <translation>签名已过期</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="115"/>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="293"/>
        <source>Signing key is missing</source>
        <translation>缺少签名密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="118"/>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="295"/>
        <source>Signing key has been revoked</source>
        <translation>签名密钥已被吊销</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="121"/>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="297"/>
        <source>Signing key has expired</source>
        <translation>签名密钥已过期</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="124"/>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="299"/>
        <source>Certificate revocation list is missing</source>
        <translation>缺少证书吊销列表</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="128"/>
        <source>Warnings</source>
        <translation>警告</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="136"/>
        <source>Adjust trust level to make it fully valid</source>
        <translation>调整信任级别以使其完全有效</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="144"/>
        <source>not present in keyring</source>
        <translation>不在密钥环中</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="151"/>
        <source>Cannot Verify due to Key Missing</source>
        <translation>由于缺少密钥无法验证</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="153"/>
        <source>The public key needed to verify this signature is not available</source>
        <translation>验证此签名所需的公钥不可用</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="162"/>
        <source>Key Revoked</source>
        <translation>密钥已吊销</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="164"/>
        <source>The signature is mathematically valid but the signing key has been revoked</source>
        <translation>签名在数学上是有效的，但签名密钥已被吊销</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="173"/>
        <source>Signature Expired</source>
        <translation>签名已过期</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="174"/>
        <source>The signature is valid but has expired</source>
        <translation>签名有效但已过期</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="182"/>
        <source>Signing Key Expired</source>
        <translation>签名密钥已过期</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="187"/>
        <source>The signing key had already expired when this signature was made</source>
        <translation>创建此签名时，签名密钥已经过期</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="193"/>
        <source>The signature is valid but the signing key has expired</source>
        <translation>签名有效但签名密钥已过期</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="202"/>
        <source>Signing Key Not Authorized</source>
        <translation>签名密钥未获授权</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="204"/>
        <source>The signature is mathematically valid but the certificate does not authorize this key to sign</source>
        <translation>签名在数学上有效，但证书未授权此密钥进行签名</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="213"/>
        <source>Verification Error</source>
        <translation>验证错误</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="215"/>
        <source>An error occurred during signature verification</source>
        <translation>签名验证过程中发生错误</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="222"/>
        <source>Unknown Error</source>
        <translation>未知错误</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="223"/>
        <source>Key Fingerprint</source>
        <translation>密钥指纹</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="230"/>
        <source>Verification process stopped due to errors.</source>
        <translation>由于出错，验证过程已停止。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="243"/>
        <source>No verifiable signatures were found in the data.</source>
        <translation>数据中未找到可验证的签名。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="317"/>
        <source>Signing key is not authorized by its certificate</source>
        <translation>签名密钥未获其证书授权</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="355"/>
        <source>The signature is valid. The data has not been tampered with.</source>
        <translation>签名有效。数据未被篡改。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="357"/>
        <source>The signature by %1 is valid. The data has not been tampered with.</source>
        <translation>%1 的签名有效。数据未被篡改。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="365"/>
        <source>The signature is fully valid and trusted. The data has not been tampered with.</source>
        <translation>签名完全有效且受信任，数据未被篡改。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="367"/>
        <source>The signature by %1 is fully valid and trusted. The data has not been tampered with.</source>
        <translation>%1 的签名完全有效且受信任，数据未被篡改。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="372"/>
        <source>The signature is valid, but the signing key is not fully trusted. You may need to set a higher trust level.</source>
        <translation>签名有效，但签名密钥未完全受信任。您可能需要提高信任级别。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="378"/>
        <source>Verification incomplete. The signing key is not in your keyring. Please import the signer&apos;s public key.</source>
        <translation>验证未完成。签名密钥不在您的密钥环中。请导入签署人的公钥。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="382"/>
        <source>The signature is valid but the signing key is not fully trusted. Consider setting a higher trust level for that key.</source>
        <translation>签名有效，但签名密钥未完全受信任。建议为该密钥设置更高的信任级别。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="386"/>
        <source>Verification completed with warnings. Please review the details.</source>
        <translation>验证完成，但存在警告。请查看详细信息。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="392"/>
        <source>Invalid signature detected. The data may have been tampered with or the signature is corrupt.</source>
        <translation>检测到无效签名。数据可能已被篡改，或签名已损坏。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="396"/>
        <source>Signature verification failed. The signing key is not authorized to make signatures.</source>
        <translation>签名验证失败。签名密钥未获授权进行签名。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="400"/>
        <source>Signature verification failed. The signing key has been revoked.</source>
        <translation>签名验证失败。签名密钥已被吊销。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="404"/>
        <source>Signature verification failed. This signature has expired.</source>
        <translation>签名验证失败。此签名已过期。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="407"/>
        <source>Signature verification failed. The signing key has expired.</source>
        <translation>签名验证失败。签名密钥已过期。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="410"/>
        <source>Cannot verify. The signing key is not available in your keyring.</source>
        <translation>无法验证。签名密钥不在您的密钥环中。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="414"/>
        <source>Signature verification failed. Please review the details.</source>
        <translation>签名验证失败。请查看详细信息。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="451"/>
        <source>Subkey</source>
        <translation>子密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="454"/>
        <source>Primary Key</source>
        <translation>主密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="456"/>
        <source>Key Create Date</source>
        <translation>密钥创建时间</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="239"/>
        <source>Could not find information that can be used for verification.</source>
        <translation>找不到可用于验证的信息。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="421"/>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="447"/>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="460"/>
        <source>Signed By</source>
        <translation>签署者</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="426"/>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="466"/>
        <source>Public Key Algo</source>
        <translation>公钥算法</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="428"/>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="468"/>
        <source>Hash Algo</source>
        <translation>哈希算法</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="114"/>
        <source>Signing Key Not to Be Trusted</source>
        <translation>签名密钥不可信任</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="130"/>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="330"/>
        <source>GnuPG marks the signing key as never valid: the signature may be a forgery</source>
        <translation>GnuPG 将签名密钥标记为永不有效：该签名可能是伪造的</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="237"/>
        <source>Weak Hash Algorithm</source>
        <translation>弱哈希算法</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="239"/>
        <source>The signature relies on %1, a hash algorithm too weak to trust, so it is not accepted</source>
        <translation>该签名依赖 %1，此哈希算法过弱而不可信任，因此不予接受</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="244"/>
        <source>Unsupported Algorithm</source>
        <translation>不支持的算法</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="246"/>
        <source>The signature uses an algorithm that cannot be checked here, so it is not accepted</source>
        <translation>该签名使用的算法无法在此检查，因此不予接受</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="380"/>
        <source>Signature relies on a weak hash algorithm (%1)</source>
        <translation>签名依赖弱哈希算法（%1）</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="385"/>
        <source>Signature uses an algorithm that cannot be checked here</source>
        <translation>签名使用的算法无法在此检查</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="440"/>
        <source>The signature was valid when it was made, but the signing key has expired since.</source>
        <translation>该签名在创建时有效，但签名密钥此后已过期。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="464"/>
        <source>Verification failed. GnuPG marks the signing key as never valid, so the signature may be a forgery.</source>
        <translation>验证失败。GnuPG 将签名密钥标记为永不有效，因此该签名可能是伪造的。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="468"/>
        <source>Verification failed. The signature uses an algorithm that cannot be checked here.</source>
        <translation>验证失败。该签名使用的算法无法在此检查。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/result_analyse/GpgVerifyResultAnalyse.cpp" line="472"/>
        <source>Verification failed. The signature relies on a hash algorithm too weak to trust.</source>
        <translation>验证失败。该签名依赖的哈希算法过弱，无法信任。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::KeyGenProfile</name>
    <message>
        <location filename="../../../../src/ui/function/KeyGenProfile.cpp" line="211"/>
        <source>DSA-2048 + ELG-2048 (Deprecated)</source>
        <translation>DSA-2048 + ELG-2048（已弃用）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenProfile.cpp" line="213"/>
        <source>Old algorithms kept only to read very old keys. Do not use for new keys.</source>
        <translation>仅为读取非常旧的密钥而保留的旧算法。请勿用于新密钥。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenProfile.cpp" line="221"/>
        <source>Ed25519 / X25519 (Modern &amp; Fast)</source>
        <translation>Ed25519 / X25519（现代 &amp; 快速）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenProfile.cpp" line="223"/>
        <source>Small, fast keys that every current OpenPGP program understands. The best choice for most people.</source>
        <translation>小巧、快速的密钥，所有当前 OpenPGP 程序都能理解。对大多数人来说是最佳选择。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenProfile.cpp" line="228"/>
        <source>Ed448 / X448 (High Security)</source>
        <translation>Ed448 / X448（高安全性）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenProfile.cpp" line="230"/>
        <source>A larger curve with a higher security margin. Some older programs cannot use it.</source>
        <translation>更大的曲线，具有更高的安全裕度。某些较旧的程序无法使用。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenProfile.cpp" line="235"/>
        <source>RSA-3072 (Balanced Compatibility)</source>
        <translation>RSA-3072（均衡兼容性）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenProfile.cpp" line="237"/>
        <source>Works with almost every OpenPGP program, including old ones. Slower and larger than elliptic curves.</source>
        <translation>几乎可与所有 OpenPGP 程序配合使用，包括旧程序。比椭圆曲线更慢且更大。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenProfile.cpp" line="242"/>
        <source>RSA-4096 (High Compatibility)</source>
        <translation>RSA-4096（高兼容性）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenProfile.cpp" line="244"/>
        <source>The widest compatibility with a larger safety margin. Slow to generate and use.</source>
        <translation>最广泛的兼容性，并具有更大的安全裕度。生成和使用速度较慢。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenProfile.cpp" line="248"/>
        <source>NIST P-384 (Standard ECC)</source>
        <translation>NIST P-384（标准 ECC）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenProfile.cpp" line="250"/>
        <source>Elliptic curves from the NIST standard, for places that require them.</source>
        <translation>来自 NIST 标准的椭圆曲线，适用于要求使用它们的场景。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenProfile.cpp" line="254"/>
        <source>Brainpool P-256 (EU Standard ECC)</source>
        <translation>Brainpool P-256（欧盟标准 ECC）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenProfile.cpp" line="256"/>
        <source>Elliptic curves required by some European standards and authorities.</source>
        <translation>部分欧洲标准和机构要求的椭圆曲线。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenProfile.cpp" line="263"/>
        <source>Ed25519 / ML-KEM-768 + X25519 (PQC Encryption Hybrid)</source>
        <translation>Ed25519 / ML-KEM-768 + X25519（PQC 加密混合）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenProfile.cpp" line="266"/>
        <source>Messages to you stay safe even against future quantum computers. Needs a recent OpenPGP program on the sender&apos;s side.</source>
        <translation>即使面对未来的量子计算机，发送给你的消息也能保持安全。发送方需要使用较新的 OpenPGP 程序。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenProfile.cpp" line="273"/>
        <source>Ed448 / ML-KEM-1024 + X448 (PQC Encryption Hybrid)</source>
        <translation>Ed448 / ML-KEM-1024 + X448（PQC 加密混合）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenProfile.cpp" line="276"/>
        <source>Quantum-resistant encryption at the highest level. Needs a recent OpenPGP program on the sender&apos;s side.</source>
        <translation>最高级别的抗量子加密。发送方需要使用较新的 OpenPGP 程序。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenProfile.cpp" line="284"/>
        <source>ML-DSA-65 + Ed25519 / ML-KEM-768 + X25519 (Full PQC Hybrid)</source>
        <translation>ML-DSA-65 + Ed25519 / ML-KEM-768 + X25519（完整 PQC 混合）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenProfile.cpp" line="287"/>
        <source>Quantum-resistant signatures and encryption. Uses the new v6 key format, which few programs read yet.</source>
        <translation>抗量子签名和加密。使用新的 v6 密钥格式，目前很少有程序能读取。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenProfile.cpp" line="293"/>
        <source>ML-DSA-87 + Ed448 / ML-KEM-1024 + X448 (Full PQC Hybrid)</source>
        <translation>ML-DSA-87 + Ed448 / ML-KEM-1024 + X448（完整 PQC 混合）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenProfile.cpp" line="296"/>
        <source>Quantum-resistant at the highest level. Uses the new v6 key format, which few programs read yet.</source>
        <translation>最高级别的抗量子能力。使用新的 v6 密钥格式，目前很少有程序能读取。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenProfile.cpp" line="300"/>
        <source>RSA-2048 (Legacy Compatibility)</source>
        <translation>RSA-3072（均衡兼容性）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenProfile.cpp" line="302"/>
        <source>Only for systems that accept nothing newer. Its safety margin is shrinking.</source>
        <translation>仅用于接受不了更新算法的程序。其安全余量正在缩小。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::KeyGenerateInfo</name>
    <message>
        <location filename="../../../../src/core/model/GpgKeyGenerateInfo.cpp" line="186"/>
        <source>None</source>
        <translation>无</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::Module::GlobalRegisterTableTreeModel::Impl</name>
    <message>
        <location filename="../../../../src/core/module/GlobalRegisterTable.cpp" line="308"/>
        <source>Leaf</source>
        <translation>叶子</translation>
    </message>
    <message>
        <location filename="../../../../src/core/module/GlobalRegisterTable.cpp" line="312"/>
        <source>Namespace</source>
        <translation>命名空间</translation>
    </message>
    <message>
        <location filename="../../../../src/core/module/GlobalRegisterTable.cpp" line="344"/>
        <source>Empty</source>
        <translation>空</translation>
    </message>
    <message>
        <location filename="../../../../src/core/module/GlobalRegisterTable.cpp" line="349"/>
        <source>String</source>
        <translation>字符串</translation>
    </message>
    <message>
        <location filename="../../../../src/core/module/GlobalRegisterTable.cpp" line="353"/>
        <source>Boolean</source>
        <translation>布尔值</translation>
    </message>
    <message>
        <location filename="../../../../src/core/module/GlobalRegisterTable.cpp" line="359"/>
        <source>Integer</source>
        <translation>整数</translation>
    </message>
    <message>
        <location filename="../../../../src/core/module/GlobalRegisterTable.cpp" line="363"/>
        <source>Number</source>
        <translation>数字</translation>
    </message>
    <message>
        <location filename="../../../../src/core/module/GlobalRegisterTable.cpp" line="366"/>
        <source>Unsupported</source>
        <translation>不支持</translation>
    </message>
    <message>
        <location filename="../../../../src/core/module/GlobalRegisterTable.cpp" line="411"/>
        <source>&lt;UNSUPPORTED&gt;</source>
        <translation>&lt;不支持&gt;</translation>
    </message>
    <message>
        <location filename="../../../../src/core/module/GlobalRegisterTable.cpp" line="448"/>
        <source>Key</source>
        <translation>密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/core/module/GlobalRegisterTable.cpp" line="451"/>
        <source>Type</source>
        <translation>类型</translation>
    </message>
    <message>
        <location filename="../../../../src/core/module/GlobalRegisterTable.cpp" line="455"/>
        <source>Value Type</source>
        <translation>值类型</translation>
    </message>
    <message>
        <location filename="../../../../src/core/module/GlobalRegisterTable.cpp" line="459"/>
        <source>Value</source>
        <translation>值</translation>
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
        <translation>默认 OpenPGP 引擎</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="83"/>
        <source>Use a custom GnuPG installation</source>
        <translation>使用自定义 GnuPG 安装</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="93"/>
        <source>Custom GnuPG installation</source>
        <translation>自定义 GnuPG 安装</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="103"/>
        <source>GPGME debug log</source>
        <translation>GPGME 调试日志</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="111"/>
        <source>Stop GnuPG daemons on exit</source>
        <translation>退出时停止 GnuPG 守护进程</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="119"/>
        <source>Binary output for file operations</source>
        <translation>文件操作使用二进制输出</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="128"/>
        <source>Keep GnuPG offline</source>
        <translation>保持 GnuPG 离线</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="135"/>
        <source>Forget cached passphrases on exit</source>
        <translation>退出时清除缓存的口令</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="146"/>
        <source>Passphrase cache time</source>
        <translation>口令缓存时间</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="153"/>
        <source>Longest passphrase cache time</source>
        <translation>最长口令缓存时间</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="161"/>
        <source>Passphrase prompt timeout</source>
        <translation>口令提示超时</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="169"/>
        <source>Passphrase requester grace period</source>
        <translation>口令请求宽限期</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="177"/>
        <source>Argon2 key derivation strength</source>
        <translation>Argon2 密钥派生强度</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="187"/>
        <source>Confirm before importing keys</source>
        <translation>导入密钥前确认</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="196"/>
        <source>Single recipient mode</source>
        <translation>单接收者模式</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="203"/>
        <source>Confirm encrypting to several recipients</source>
        <translation>加密给多个接收者前确认</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="212"/>
        <source>Remember checked keys</source>
        <translation>记住已勾选的密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="220"/>
        <source>Undoable operations</source>
        <translation>可撤销的操作</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="227"/>
        <source>Restore text editor pages</source>
        <translation>恢复文本编辑器页面</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="235"/>
        <source>Default workspace view</source>
        <translation>默认工作区视图</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="243"/>
        <source>File panel starting folder</source>
        <translation>文件面板起始文件夹</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="252"/>
        <source>Show the file type column</source>
        <translation>显示文件类型列</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="260"/>
        <source>Days before a key counts as expiring soon</source>
        <translation>密钥被视为即将过期的天数</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="268"/>
        <source>Fetch missing keys automatically</source>
        <translation>自动获取缺失的密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="277"/>
        <source>Which modules to load</source>
        <translation>要加载的模块</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="287"/>
        <source>Language</source>
        <translation>语言</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="295"/>
        <source>Theme</source>
        <translation>主题</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="303"/>
        <source>Show the first-run wizard</source>
        <translation>显示首次运行向导</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="313"/>
        <source>Log level</source>
        <translation>日志级别</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="322"/>
        <source>Log lines kept in memory</source>
        <translation>内存中保留的日志行数</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="333"/>
        <source>Secure level</source>
        <translation>安全级别</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="341"/>
        <source>Application key protection</source>
        <translation>应用程序密钥保护</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="353"/>
        <source>System credential store (legacy)</source>
        <translation>系统凭据存储（旧版）</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="363"/>
        <source>Where profile files are opened</source>
        <translation>配置文件打开位置</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="373"/>
        <source>Never check for updates</source>
        <translation>从不检查更新</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="380"/>
        <source>Use a proxy</source>
        <translation>使用代理</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="386"/>
        <source>Proxy type</source>
        <translation>代理类型</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="392"/>
        <source>Proxy host</source>
        <translation>代理主机</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="398"/>
        <source>Proxy port</source>
        <translation>代理端口</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="404"/>
        <source>Proxy user name</source>
        <translation>代理用户名</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="411"/>
        <source>Proxy password</source>
        <translation>代理密码</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="420"/>
        <source>Workspace folder</source>
        <translation>工作区文件夹</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="539"/>
        <source>OpenPGP engine and GnuPG</source>
        <translation>OpenPGP 引擎与 GnuPG</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="542"/>
        <source>rPGP passphrase handling</source>
        <translation>rPGP 口令处理</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="545"/>
        <source>Everyday behaviour</source>
        <translation>日常行为</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="548"/>
        <source>Language and appearance</source>
        <translation>语言与外观</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="551"/>
        <source>Diagnostics</source>
        <translation>诊断</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="554"/>
        <source>Key protection</source>
        <translation>密钥保护</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="557"/>
        <source>Network and proxy</source>
        <translation>网络与代理</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="560"/>
        <source>Workspace</source>
        <translation>工作区</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="563"/>
        <source>Remembered layout</source>
        <translation>记住的布局</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="574"/>
        <source>Which engine runs, which GnuPG it uses, and how GnuPG behaves.</source>
        <translation>运行哪个引擎、使用哪个 GnuPG，以及 GnuPG 的行为方式。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="578"/>
        <source>How long passphrases are kept and how keys are derived.</source>
        <translation>口令保留多长时间以及密钥如何派生。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="582"/>
        <source>Confirmations, recipients, the editor and the file panel.</source>
        <translation>确认、接收者、编辑器和文件面板。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="586"/>
        <source>Language, theme and the first-run wizard.</source>
        <translation>语言、主题和首次运行向导。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="590"/>
        <source>How much is written to the log.</source>
        <translation>写入日志的内容量。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="593"/>
        <source>How this profile&apos;s own key is protected.</source>
        <translation>此配置文件自身的密钥如何受到保护。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="597"/>
        <source>Update checks and the proxy.</source>
        <translation>更新检查和代理。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="600"/>
        <source>Where files are kept.</source>
        <translation>文件存放位置。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/function/SettingCatalog.h" line="603"/>
        <source>Remembered tab orders and column choices.</source>
        <translation>记住的标签页顺序和列选择。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::Shell::KeyPresentation</name>
    <message>
        <location filename="../../../../src/ui/main_window/KeyActionState.cpp" line="61"/>
        <source>The secret of this key&apos;s primary key is not here, so the key cannot be changed here.</source>
        <translation>此密钥主密钥的私钥不在此处，因此无法在此处更改该密钥。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyActionState.cpp" line="66"/>
        <source>This key has been revoked and is changed no more.</source>
        <translation>此密钥已被吊销，无法再更改。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="154"/>
        <source>Delete this key?</source>
        <translation>删除此密钥？</translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="156"/>
        <source>Delete these %n keys?</source>
        <translation>
            <numerusform>删除这 %n 个密钥？</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="163"/>
        <source>This is your own key: its secret key is deleted with it. Without it you can no longer read messages encrypted to it or sign with it. Back it up first if you may need it again. This cannot be undone.</source>
        <translation>这是你自己的密钥：删除它时其私钥也会一并删除。没有它，你将无法再读取加密给它的消息，也无法用它签名。如果你以后可能还需要它，请先备份。此操作无法撤销。</translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="169"/>
        <source>%n of them are your own keys: their secret keys are deleted with them. Without them you can no longer read messages encrypted to them or sign with them. Back them up first if you may need them again. This cannot be undone.</source>
        <translation>
            <numerusform>其中 %n 个是你自己的密钥：删除它们时其私钥也会一并删除。没有它们，你将无法再读取加密给它们的消息，也无法用它们签名。如果你以后可能还需要它们，请先备份。此操作无法撤销。</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="179"/>
        <source>Only the key groups are deleted; the keys in them stay.</source>
        <translation>仅删除密钥组，其中的密钥会保留。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="183"/>
        <source>You will no longer be able to encrypt to this key or check its signatures until you import it again.</source>
        <translation>在再次导入此密钥之前，你将无法再加密给此密钥，也无法检查它的签名。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="188"/>
        <source>You will no longer be able to encrypt to these keys or check their signatures until you import them again.</source>
        <translation>在再次导入这些密钥之前，你将无法再加密给这些密钥，也无法检查它们的签名。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI</name>
    <message>
        <location filename="../../../../src/ui/function/KeyGenerateHelper.cpp" line="270"/>
        <source>Short Name</source>
        <translation>短名称</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenerateHelper.cpp" line="271"/>
        <source>The name &quot;%1&quot; is shorter than five characters. Short names are allowed, but they are often a typo and make the key harder for others to recognise.

Do you want to continue?</source>
        <translation>名称“%1”少于五个字符。允许短名称，但它们通常是拼写错误，并且会使其他人更难识别该密钥。

是否继续？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/MoveKeyToCard.cpp" line="50"/>
        <source>Signature (OPENPGP.1)</source>
        <translation>签名 (OPENPGP.1)</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/MoveKeyToCard.cpp" line="53"/>
        <source>Encryption (OPENPGP.2)</source>
        <translation>加密 (OPENPGP.2)</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/MoveKeyToCard.cpp" line="56"/>
        <source>Authentication (OPENPGP.3)</source>
        <translation>认证 (OPENPGP.3)</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/MoveKeyToCard.cpp" line="75"/>
        <source>Select Card Slot</source>
        <translation>选择卡槽</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/MoveKeyToCard.cpp" line="76"/>
        <source>This key can be stored in more than one slot. Where should it be stored?</source>
        <translation>此密钥可存储在多个卡槽中。应将其存储在哪里？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/MoveKeyToCard.cpp" line="97"/>
        <source>No Smart Card</source>
        <translation>无智能卡</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/MoveKeyToCard.cpp" line="98"/>
        <source>No OpenPGP smart card was detected. Insert a card and try again.</source>
        <translation>未检测到 OpenPGP 智能卡。请插入卡片后重试。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/MoveKeyToCard.cpp" line="108"/>
        <source>Select Smart Card</source>
        <translation>选择智能卡</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/MoveKeyToCard.cpp" line="109"/>
        <source>Move the key to which card?</source>
        <translation>将密钥移动到哪张卡？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/MoveKeyToCard.cpp" line="124"/>
        <source>Back Up Secret Key</source>
        <translation>备份私钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/MoveKeyToCard.cpp" line="125"/>
        <source>Do you want to export a backup of the secret key before moving it to the card? After the move the key can only be used through the card.</source>
        <translation>在将私钥移至智能卡之前，是否要导出其备份？移动后，该密钥只能通过智能卡使用。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/MoveKeyToCard.cpp" line="130"/>
        <source>Back Up First</source>
        <translation>先备份</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/MoveKeyToCard.cpp" line="133"/>
        <source>Continue Without Backup</source>
        <translation>继续而不备份</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/MoveKeyToCard.cpp" line="155"/>
        <source>Export Secret Key Backup</source>
        <translation>导出私钥备份</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/MoveKeyToCard.cpp" line="158"/>
        <source>Key Files</source>
        <translation>密钥文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/MoveKeyToCard.cpp" line="164"/>
        <source>Export Error</source>
        <translation>导出错误</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/MoveKeyToCard.cpp" line="165"/>
        <source>Couldn&apos;t open %1 for writing</source>
        <translation>无法打开 %1 进行写入</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/MoveKeyToCard.cpp" line="187"/>
        <source>Move Key to Smart Card</source>
        <translation>将密钥移至智能卡</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/MoveKeyToCard.cpp" line="191"/>
        <source>&lt;h3&gt;You are about to move a private key onto a smart card.&lt;/h3&gt;&lt;b&gt;KeyID:&lt;/b&gt; %1&lt;br/&gt;&lt;br/&gt;This &lt;b&gt;moves&lt;/b&gt; the key: its private part is removed from this computer and only a card reference (stub) remains. Afterwards the key can only be used through the card. This action is &lt;b&gt;irreversible&lt;/b&gt;.&lt;br/&gt;&lt;br/&gt;Do you want to continue?</source>
        <translation>&lt;h3&gt;您即将将私钥移至智能卡。&lt;/h3&gt;&lt;b&gt;密钥ID：&lt;/b&gt;%1&lt;br/&gt;&lt;br/&gt;此操作将&lt;b&gt;移动&lt;/b&gt;密钥：其私钥部分将从本计算机中移除，仅保留卡引用（存根）。之后，该密钥只能通过智能卡使用。此操作&lt;b&gt;不可逆&lt;/b&gt;。&lt;br/&gt;&lt;br/&gt;是否继续？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/MoveKeyToCard.cpp" line="214"/>
        <source>This key has no capability that can be stored on a smart card.</source>
        <translation>此密钥没有可存储在智能卡上的功能。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/MoveKeyToCard.cpp" line="242"/>
        <source>The key was moved to the smart card successfully.</source>
        <translation>密钥已成功移至智能卡。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GpgErrorMessageBox.cpp" line="40"/>
        <source>Success</source>
        <translation>成功</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GpgErrorMessageBox.cpp" line="53"/>
        <source>Failure</source>
        <translation>失败</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ImportKey.cpp" line="77"/>
        <location filename="../../../../src/ui/function/ImportKey.cpp" line="87"/>
        <location filename="../../../../src/ui/function/ShowKeyDetails.cpp" line="41"/>
        <source>Error</source>
        <translation>错误</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ImportKey.cpp" line="67"/>
        <source>Open Key</source>
        <translation>打开密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/OpenPGPEnvGuard.cpp" line="51"/>
        <source>No Usable Key Database</source>
        <translation>没有可用的密钥数据库</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/OpenPGPEnvGuard.cpp" line="53"/>
        <source>None of the configured key databases could be opened. This usually means the folder was moved or deleted, or is on a drive that is not currently available.</source>
        <translation>无法打开任何已配置的密钥数据库。这通常意味着文件夹已被移动或删除，或者位于当前不可用的驱动器上。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/OpenPGPEnvGuard.cpp" line="59"/>
        <source>You can change where your key databases live in Settings, under Key Databases. Details: %1</source>
        <translation>您可以在“设置”中的“密钥数据库”下更改密钥数据库的位置。详细信息：%1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/OpenPGPEnvGuard.cpp" line="68"/>
        <source>Cannot Prepare Application Data</source>
        <translation>无法准备应用程序数据</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/OpenPGPEnvGuard.cpp" line="70"/>
        <source>GpgFrontend could not set up the folders it needs to store its data. Please check that the application data folder is writable. Details: %1</source>
        <translation>GpgFrontend 无法设置存储数据所需的文件夹。请检查应用程序数据文件夹是否可写。详细信息：%1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/OpenPGPEnvGuard.cpp" line="79"/>
        <source>Key Database Could Not Be Opened</source>
        <translation>无法打开密钥数据库</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/OpenPGPEnvGuard.cpp" line="81"/>
        <source>The key database was found but could not be loaded. It may be in use by another program, or its permissions may have changed. Details: %1</source>
        <translation>找到密钥数据库，但无法加载。它可能正被其他程序使用，或其权限可能已更改。详细信息：%1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/OpenPGPEnvGuard.cpp" line="93"/>
        <source>No Supported OpenPGP Engine Found</source>
        <translation>未找到受支持的 OpenPGP 引擎</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/OpenPGPEnvGuard.cpp" line="95"/>
        <source>It seems that no supported OpenPGP engine is available. Please check your if GpgFrontend is properly installed and try again. Reason: %1</source>
        <translation>似乎没有可用的受支持的 OpenPGP 引擎。请检查 GpgFrontend 是否正确安装，然后重试。原因: %1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GpgErrorMessageBox.cpp" line="41"/>
        <source>Operation completed successfully.</source>
        <translation>操作成功完成。</translation>
    </message>
    <message>
        <source>Operation Not Supported</source>
        <translation type="vanished">操作不受支持</translation>
    </message>
    <message>
        <source>The current OpenPGP engine does not support this operation. Please use a supported engine or upgrade the engine version.</source>
        <translation type="vanished">当前 OpenPGP 引擎不支持此操作。请使用受支持的引擎或升级引擎版本。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GpgErrorMessageBox.cpp" line="54"/>
        <source>Gpg Operation failed.</source>
        <translation>Gpg 操作失败。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GpgErrorMessageBox.cpp" line="56"/>
        <source>Error code: %1</source>
        <translation>错误代码：%1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GpgErrorMessageBox.cpp" line="59"/>
        <source>Source:  %1</source>
        <translation>来源：%1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GpgErrorMessageBox.cpp" line="62"/>
        <source>Description: %1</source>
        <translation>描述：%1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GpgErrorMessageBox.cpp" line="65"/>
        <source>Error Message: %1</source>
        <translation>错误信息：%1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ImportKey.cpp" line="69"/>
        <source>Keyring files</source>
        <translation>密钥环文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ImportKey.cpp" line="78"/>
        <source>Cannot open this file. Please make sure that this is a regular file and it&apos;s readable.</source>
        <translation>无法打开此文件。请确保这是一个普通文件，并且有读取权限。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ImportKey.cpp" line="88"/>
        <source>The target file is too large for a keyring.</source>
        <translation>目标文件对于密钥环来说太大。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ImportKey.cpp" line="97"/>
        <source>File Open Failed</source>
        <translation>文件打开失败</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ImportKey.cpp" line="98"/>
        <source>Failed to open file: </source>
        <translation>打开文件失败：</translation>
    </message>
    <message>
        <source>Processing</source>
        <translation type="vanished">处理中</translation>
    </message>
    <message>
        <source>Failed to execute command.</source>
        <translation type="vanished">执行命令失败。</translation>
    </message>
    <message>
        <source>Succeed in executing command.</source>
        <translation type="vanished">成功执行命令。</translation>
    </message>
    <message>
        <source>Warning</source>
        <translation type="vanished">警告</translation>
    </message>
    <message>
        <source>Finished executing command.</source>
        <translation type="vanished">命令执行完毕。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ShowKeyDetails.cpp" line="42"/>
        <source>Key Not Found.</source>
        <translation>未找到密钥。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/MoveKeyToCard.cpp" line="163"/>
        <source>All Files</source>
        <translation>所有文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ImportKey.cpp" line="127"/>
        <location filename="../../../../src/ui/function/ImportKey.cpp" line="204"/>
        <source>Import Keys</source>
        <translation>导入密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ImportKey.cpp" line="129"/>
        <source>You&apos;ve dropped something on the key list.
GpgFrontend will now try to import key(s).</source>
        <translation>您已将内容拖放到密钥列表。
GpgFrontend 现在将尝试导入密钥。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ImportKey.cpp" line="134"/>
        <source>Ask before importing keys next time.</source>
        <translation>下次导入密钥前询问。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ImportKey.cpp" line="181"/>
        <source>Reading Keys</source>
        <translation>正在读取密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ImportKey.cpp" line="205"/>
        <source>These files were not imported: they are not readable files, or too large for a keyring.

%1</source>
        <translation>这些文件未被导入：它们不是可读文件，或对于密钥环来说太大。

%1</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::ADSKsPicker</name>
    <message>
        <location filename="../../../../src/ui/dialog/ADSKsPicker.cpp" line="65"/>
        <source>Confirm</source>
        <translation>确认</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/ADSKsPicker.cpp" line="66"/>
        <source>Cancel</source>
        <translation>取消</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/ADSKsPicker.cpp" line="77"/>
        <source>No Subkeys Selected</source>
        <translation>没有选择任何子密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/ADSKsPicker.cpp" line="78"/>
        <source>Please select at least one Subkey.</source>
        <translation>请至少选择一个子密钥。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/ADSKsPicker.cpp" line="88"/>
        <source>Select ADSK(s)</source>
        <translation>选择 ADSK(s)</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/ADSKsPicker.cpp" line="93"/>
        <source>ADSK (Additional Decryption Subkey) allows others to encrypt data for you without having access to your private key. You are only allow to check subkeys with encryption capability.</source>
        <translation>ADSK（附加解密子密钥）允许他人为你加密数据，而无需访问你的私钥。您只能选中具有加密功能的子密钥。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/ADSKsPicker.cpp" line="117"/>
        <source>ADSKs Picker</source>
        <translation>ADSK选择器</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/ADSKsPicker.cpp" line="137"/>
        <source>Key ID: %1 Reason: %2</source>
        <translation>密钥 ID: %1 原因: %2</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/ADSKsPicker.cpp" line="149"/>
        <source>Unknown Error</source>
        <translation>未知错误</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/ADSKsPicker.cpp" line="150"/>
        <source>Caught unknown error while exporting the key.</source>
        <translation>在导出密钥时发生未知错误。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/ADSKsPicker.cpp" line="167"/>
        <source>Failed</source>
        <translation>失败</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/ADSKsPicker.cpp" line="168"/>
        <source>Partially Failed</source>
        <translation>部分失败</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/ADSKsPicker.cpp" line="171"/>
        <source>Failed to add all selected subkeys.</source>
        <translation>无法添加所有选中的子密钥。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/ADSKsPicker.cpp" line="172"/>
        <source>Some subkeys failed to be added as ADSKs.</source>
        <translation>部分选中的子密钥未能添加为 ADSK。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/ADSKsPicker.cpp" line="91"/>
        <source>Subkeys to add as ADSKs:</source>
        <translation>要添加为 ADSK 的子密钥：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/ADSKsPicker.cpp" line="153"/>
        <source>Caught unknown error while adding the subkeys as ADSKs.</source>
        <translation>将子密钥添加为 ADSK 时遇到未知错误。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::AboutDialog</name>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="192"/>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="202"/>
        <source>About</source>
        <translation>关于</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="203"/>
        <source>Build Information</source>
        <translation>构建信息</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="205"/>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="726"/>
        <source>Status</source>
        <translation>状态</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="208"/>
        <source>Rust Engine</source>
        <translation>Rust 引擎</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="204"/>
        <source>Translators</source>
        <translation>翻译者</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::AboutStatusInfo</name>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutStatusInfo.cpp" line="41"/>
        <source>Memory</source>
        <translation>内存</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutStatusInfo.cpp" line="43"/>
        <source>Not written to this disk in the normal course of things.</source>
        <translation>正常情况下不会写入此磁盘。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutStatusInfo.cpp" line="50"/>
        <source>An encrypted folder</source>
        <translation>加密文件夹</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutStatusInfo.cpp" line="52"/>
        <source>Only this session can read it.</source>
        <translation>仅此会话可读取。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutStatusInfo.cpp" line="57"/>
        <source>An ordinary folder on this disk</source>
        <translation>此磁盘上的普通文件夹</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutStatusInfo.cpp" line="59"/>
        <source>Nothing here could hold it in memory or encrypt it.</source>
        <translation>此处无法在内存中保存或加密它。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutStatusInfo.cpp" line="69"/>
        <source>Profile:</source>
        <translation>配置文件：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutStatusInfo.cpp" line="71"/>
        <source>Profile Type:</source>
        <translation>配置文件类型：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutStatusInfo.cpp" line="81"/>
        <source>The profile this computer starts on, in your user data folder.</source>
        <translation>此计算机在用户数据文件夹中启动时使用的配置文件。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutStatusInfo.cpp" line="92"/>
        <source>Kept beside the application, so it travels with it.</source>
        <translation>保存在应用程序旁边，随应用程序一起移动。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutStatusInfo.cpp" line="105"/>
        <source>Opened from a profile file</source>
        <translation>从配置文件打开</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutStatusInfo.cpp" line="109"/>
        <source>Temporary. It disappears when this window closes, and closing asks whether to save your changes back into the file.</source>
        <translation>临时。此窗口关闭时消失，关闭时会询问是否将更改保存回文件。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutStatusInfo.cpp" line="120"/>
        <source>Temporary</source>
        <translation>临时</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutStatusInfo.cpp" line="122"/>
        <source>Not kept on this computer. Everything in it is destroyed when this window closes.</source>
        <translation>不保存在此计算机上。此窗口关闭时，其中的所有内容都会被销毁。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutStatusInfo.cpp" line="131"/>
        <source>Kept on this computer</source>
        <translation>保存在此计算机上</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutStatusInfo.cpp" line="141"/>
        <source>System keychain</source>
        <translation>系统钥匙链</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutStatusInfo.cpp" line="145"/>
        <source>PIN at startup</source>
        <translation>启动时 PIN</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutStatusInfo.cpp" line="149"/>
        <source>No extra protection</source>
        <translation>无额外保护</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutStatusInfo.cpp" line="159"/>
        <source>This profile can leave this computer, so the system keychain is not offered: a key sealed with one computer&apos;s keychain cannot be opened on another.</source>
        <translation>此配置文件可离开此计算机，因此不提供系统钥匙链：使用一台计算机的钥匙链密封的密钥无法在另一台计算机上打开。</translation>
    </message>
    <message>
        <source>Inside this profile</source>
        <translation type="vanished">在此配置文件内</translation>
    </message>
    <message>
        <source>This computer&apos;s GnuPG keyring</source>
        <translation type="vanished">本机的 GnuPG 密钥环</translation>
    </message>
    <message>
        <source>The package carries none of its own.</source>
        <translation type="vanished">该包不携带自身信息。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::AdvancedTab</name>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="98"/>
        <source>Security</source>
        <translation>安全</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="113"/>
        <source>wipe freed memory</source>
        <translation>擦除已释放内存</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="115"/>
        <source>also lock memory pages</source>
        <translation>同时锁定内存页</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="117"/>
        <source>also rotate keys weekly</source>
        <translation>每周轮换密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="119"/>
        <source>no extra hardening</source>
        <translation>无额外加固</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="128"/>
        <source>How aggressively the application protects your secrets. Higher levels cost some performance.</source>
        <translation>应用保护秘密的强度。级别越高，性能损失越大。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="130"/>
        <source>Secure Level:</source>
        <translation>安全级别：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="136"/>
        <source>No extra protection (default)</source>
        <translation>无额外保护（默认）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="139"/>
        <source>System keychain</source>
        <translation>系统钥匙链</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="141"/>
        <source>PIN at startup</source>
        <translation>启动时输入PIN</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="144"/>
        <source>How the application key file is protected on disk. The system keychain keeps a secret on this computer and never asks you for a password; a PIN is asked for each time the application starts.</source>
        <translation>应用密钥文件在磁盘上的保护方式。系统钥匙链在本机保存秘密，不会要求您输入密码；每次应用启动时要求输入PIN。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="148"/>
        <source>Change PIN…</source>
        <translation>更改PIN…</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="153"/>
        <source>Application Key Protection:</source>
        <translation>应用程序密钥保护：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="156"/>
        <source>Weekly key rotation offers little protection while the application key itself is stored unprotected on disk. Consider using the system keychain or a PIN.</source>
        <translation>每周密钥轮换提供的保护很少，而应用程序密钥本身却未受保护地存储在磁盘上。请考虑使用系统钥匙链或PIN。</translation>
    </message>
    <message>
        <source>Verify signed libraries and binaries at startup</source>
        <translation type="vanished">启动时验证签名的库和二进制文件</translation>
    </message>
    <message>
        <source>Check that the shipped libraries and executables still match the signatures made at build time. The application refuses to start if the check fails.</source>
        <translation type="vanished">检查随附的库和可执行文件是否仍与构建时生成的签名匹配。如果检查失败，应用程序将拒绝启动。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="164"/>
        <source>Diagnostics</source>
        <translation>诊断</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="171"/>
        <source>Trace</source>
        <translation>跟踪</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="172"/>
        <source>Debug</source>
        <translation>调试</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="173"/>
        <source>Info</source>
        <translation>信息</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="174"/>
        <source>Warning</source>
        <translation>警告</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="176"/>
        <source>Error</source>
        <translation>错误</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="178"/>
        <source>Fatal</source>
        <translation>致命</translation>
    </message>
    <message>
        <source>The least severe message that still gets written to the log. Debug is the most detailed and writes the most to disk.</source>
        <translation type="vanished">仍会被写入日志的最低严重性消息。调试级别最详细，写入磁盘的数据最多。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="180"/>
        <source>The least severe message that still gets written to the log. Trace is the most detailed and writes the most to disk; it adds detailed per-item output from modules that Debug leaves out.</source>
        <translation>仍会写入日志的最低严重性级别。跟踪是最详细且写入磁盘最多的级别；它添加了调试级别未包含的模块的详细逐项输出。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="183"/>
        <source>Log Level:</source>
        <translation>日志级别：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="187"/>
        <source> entries</source>
        <translation> 条目</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="189"/>
        <source>How many recent log messages are kept in memory for crash reports and the log viewer. Larger values use more memory.</source>
        <translation>为崩溃报告和日志查看器在内存中保留多少条最近的日志消息。较大的值会占用更多内存。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="191"/>
        <source>Log Ring Buffer:</source>
        <translation>日志环形缓冲区：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="194"/>
        <source>These settings are read once while the application starts, so a change only takes effect after a restart.</source>
        <translation>这些设置仅在应用程序启动时读取一次，因此更改后需要重启才能生效。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="200"/>
        <source>Some settings on this page are fixed by the ENV.ini file next to the application and cannot be changed here. Edit that file to change them.</source>
        <translation>此页面上的某些设置由应用程序旁的 ENV.ini 文件固定，无法在此更改。请编辑该文件以修改它们。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="249"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="517"/>
        <source>System Keychain Unavailable</source>
        <translation>系统钥匙链不可用</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="250"/>
        <source>The system credential store could not be used, so the application key cannot be protected with it.</source>
        <translation>无法使用系统凭据存储，因此无法用它保护应用程序密钥。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="253"/>
        <source>On Linux this needs a running secret service, such as GNOME Keyring or KWallet, and it must be unlocked.</source>
        <translation>在 Linux 上，这需要运行中的密钥服务，如 GNOME Keyring 或 KWallet，并且必须已解锁。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="283"/>
        <source>Turn Off Weekly Key Rotation?</source>
        <translation>关闭每周密钥轮换？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="284"/>
        <source>At the %1 level the application saves your data with a key that changes every week. Choosing a lower level stops loading those keys, so anything saved while this level was on can no longer be read and is deleted after a short grace period.</source>
        <translation>在 %1 级别，应用程序使用每周更换的密钥保存数据。选择较低级别将停止加载这些密钥，因此在此级别开启期间保存的任何数据将无法再读取，并在短暂的宽限期后被删除。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="290"/>
        <source>Lower the level anyway?</source>
        <translation>仍然降低级别？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="316"/>
        <source>Fixed by ENV.ini and cannot be changed here.</source>
        <translation>由 ENV.ini 固定，无法在此更改。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="388"/>
        <source>This profile was opened from a file, and the passphrase that opens that file also protects its key. To change it, export the profile again with a new passphrase.</source>
        <translation>此配置文件是从文件打开的，打开该文件的口令也保护其密钥。要更改它，请使用新口令重新导出配置文件。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="403"/>
        <source>This is a temporary profile. Its key is held in memory only and is destroyed when the window closes, so there is nothing to protect.</source>
        <translation>这是一个临时配置文件。其密钥仅保存在内存中，窗口关闭时即被销毁，因此无需保护。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="418"/>
        <source>Not available for a profile file: the file is meant to be opened on another computer, possibly running another operating system, where a secret stored in this computer&apos;s credential store cannot be read. Use a PIN, or no protection.</source>
        <translation>配置文件不可用：该文件旨在另一台计算机上打开，可能运行其他操作系统，在此计算机凭据存储中存储的机密无法读取。请使用 PIN 或不加保护。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="423"/>
        <source>Not available in portable mode: a portable installation must not depend on secrets stored on one particular computer.</source>
        <translation>便携模式下不可用：便携安装不得依赖存储在某台特定计算机上的机密。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="431"/>
        <source>No system credential store is available on this computer. On Linux this needs a running secret service, such as GNOME Keyring or KWallet, and the libsecret client library (libsecret-1-0 on Debian and Ubuntu, libsecret on Fedora).</source>
        <translation>此计算机上没有可用的系统凭据存储。在 Linux 上，这需要运行秘密服务，例如 GNOME Keyring 或 KWallet，以及 libsecret 客户端库（在 Debian 和 Ubuntu 上为 libsecret-1-0，在 Fedora 上为 libsecret）。</translation>
    </message>
    <message>
        <source>No system credential store is available on this computer. On Linux this needs a running secret service, such as GNOME Keyring or KWallet.</source>
        <translation type="vanished">此计算机上没有可用的系统凭据存储。在 Linux 上，这需要运行秘密服务，例如 GNOME Keyring 或 KWallet。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="518"/>
        <source>The application key could not be protected with the system keychain, so it has been left exactly as it was.</source>
        <translation>无法使用系统钥匙链保护应用程序密钥，因此已保持原样。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="522"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="572"/>
        <source>Application Key Error</source>
        <translation>应用程序密钥错误</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="523"/>
        <source>The application key could not be re-protected: %1.</source>
        <translation>无法重新保护应用程序密钥：%1。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="526"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="574"/>
        <source>It has been left exactly as it was, so nothing has been lost.</source>
        <translation>它已保持原样，因此没有丢失任何内容。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="555"/>
        <source>The current PIN is not correct.</source>
        <translation>当前 PIN 不正确。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="566"/>
        <source>PIN Changed</source>
        <translation>PIN 已更改</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="567"/>
        <source>The application PIN has been changed.</source>
        <translation>应用程序 PIN 已更改。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="573"/>
        <source>The PIN could not be changed: %1.</source>
        <translation>无法更改 PIN：%1。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="182"/>
        <source>Some settings on this page are fixed by this profile&apos;s deployment overrides, kept in its profile.json, and cannot be changed here. Edit that file to change them.</source>
        <translation>此页面上的某些设置由该配置文件的部署覆盖项固定，这些覆盖项保存在其 profile.json 中，无法在此更改。请编辑该文件以修改它们。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAdvanced.cpp" line="270"/>
        <source>Fixed by this profile&apos;s profile.json and cannot be changed here.</source>
        <translation>由该配置文件的 profile.json 固定，无法在此更改。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::AppKeyPinDialog</name>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="62"/>
        <source>Unlock Application Key</source>
        <translation>解锁应用程序密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="65"/>
        <source>Change Application PIN</source>
        <translation>更改应用程序PIN</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="68"/>
        <source>Set an Application PIN</source>
        <translation>设置应用程序PIN</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="74"/>
        <source>This PIN encrypts the application key on disk. You will be asked for it every time the application starts.</source>
        <translation>此PIN用于加密磁盘上的应用程序密钥。每次应用程序启动时都会要求输入。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="77"/>
        <source>This application&apos;s key is protected by a PIN. Enter it to continue.</source>
        <translation>此应用程序的密钥受PIN保护。输入PIN以继续。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="82"/>
        <source>Current PIN</source>
        <translation>当前PIN</translation>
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
        <translation>新PIN</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="87"/>
        <source>Confirm</source>
        <translation>确认</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="88"/>
        <source>Show PIN</source>
        <translation>显示PIN</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="89"/>
        <source>Strength</source>
        <translation>强度</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="112"/>
        <source>If you forget this PIN, everything the application has encrypted becomes permanently unreadable. There is no recovery.</source>
        <translation>如果忘记此PIN，应用程序加密的所有内容将永久无法读取。无法恢复。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="106"/>
        <source>This PIN cannot be recovered if it is lost.</source>
        <translation>此PIN丢失后无法恢复。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="104"/>
        <source>Use at least %1 characters.</source>
        <translation>至少使用%1个字符。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="92"/>
        <source>Unlock</source>
        <translation>解锁</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="93"/>
        <source>OK</source>
        <translation>确定</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="99"/>
        <source>Quit</source>
        <translation>退出</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/AppKeyPinDialog.cpp" line="122"/>
        <source>Forgot PIN? Reset…</source>
        <translation>忘记PIN？重置…</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="118"/>
        <source>The PIN must be at least %1 characters.</source>
        <translation>PIN必须至少%1个字符。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="119"/>
        <source>The two PINs do not match.</source>
        <translation>两次输入的PIN不匹配。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::AppearanceTab</name>
    <message>
        <source>General</source>
        <translation type="vanished">通用</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAppearance.cpp" line="149"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsAppearance.cpp" line="150"/>
        <source>Theme</source>
        <translation>主题</translation>
    </message>
    <message>
        <source>Toolbar Icon</source>
        <translation type="vanished">工具栏图标</translation>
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
        <translation>操作</translation>
    </message>
    <message>
        <source>IM actions turn the text into one compact line that is safe to paste into an instant messenger.</source>
        <translation type="vanished">IM 操作将文本转换为紧凑的一行，可安全粘贴到即时通讯工具中。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAppearance.cpp" line="187"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsAppearance.cpp" line="199"/>
        <source>Font Family</source>
        <translation>字体家族</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAppearance.cpp" line="189"/>
        <source>Tab Size</source>
        <translation>制表符大小</translation>
    </message>
    <message>
        <source>Text Direction</source>
        <translation type="vanished">文字方向</translation>
    </message>
    <message>
        <source>Automatic</source>
        <translation type="vanished">自动</translation>
    </message>
    <message>
        <source>Left-to-Right</source>
        <translation type="vanished">从左到右</translation>
    </message>
    <message>
        <source>Right-to-Left</source>
        <translation type="vanished">从右到左</translation>
    </message>
    <message>
        <source>Which way the message text runs. Automatic follows the first letter of the text, so a message written in Arabic, Hebrew or Persian reads from the right on its own. Applies to the editor tabs and to the status panel.</source>
        <translation type="vanished">消息文本的排列方向。自动模式会跟随文本的第一个字母，因此用阿拉伯语、希伯来语或波斯语编写的消息会自动从右侧阅读。适用于编辑器标签页和状态面板。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAppearance.cpp" line="191"/>
        <source>Show all fonts</source>
        <translation>显示所有字体</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAppearance.cpp" line="193"/>
        <source>Also offer proportional fonts for both surfaces below. They line up best with a monospaced one, but scripts such as Arabic are only shaped correctly by a font that covers them, and the monospaced font shipped with GpgFrontend covers Latin, Greek and Cyrillic only.</source>
        <translation>同时为以下两个界面提供比例字体。等宽字体最适合对齐，但像阿拉伯语这样的文字只有使用支持它们的字体才能正确显示，而 GpgFrontend 自带的等宽字体仅覆盖拉丁语、希腊语和西里尔字母。</translation>
    </message>
    <message>
        <source>Also offer proportional fonts for both surfaces below. They line up best with a monospaced one, but scripts such as Arabic are only shaped correctly by a font that covers them.</source>
        <translation type="vanished">下面两处也提供比例字体。等宽字体的对齐效果最好，但阿拉伯文等文字只有使用覆盖该文字的字体才能正确显示。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAppearance.cpp" line="198"/>
        <source>Status Panel</source>
        <translation>状态面板</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAppearance.cpp" line="160"/>
        <source>just text</source>
        <translation>只显示文字</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAppearance.cpp" line="152"/>
        <source>Toolbar</source>
        <translation>工具栏</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAppearance.cpp" line="154"/>
        <source>Icon Size</source>
        <translation>图标大小</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAppearance.cpp" line="159"/>
        <source>Icon Style</source>
        <translation>图标样式</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAppearance.cpp" line="161"/>
        <source>just icons</source>
        <translation>只显示图标</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAppearance.cpp" line="162"/>
        <source>text and icons</source>
        <translation>文字和图标</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAppearance.cpp" line="168"/>
        <source>On click</source>
        <translation>点击时</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAppearance.cpp" line="170"/>
        <source>What a click on the Encrypt and Decrypt toolbar buttons does. The other ticked actions of the row stay in the list shown on right-click.</source>
        <translation>单击“加密”和“解密”工具栏按钮时执行的操作。该行中其他已勾选的操作仍会保留在右键单击时显示的列表中。</translation>
    </message>
    <message>
        <source>Style</source>
        <translation type="vanished">样式</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAppearance.cpp" line="188"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsAppearance.cpp" line="200"/>
        <source>Font Size</source>
        <translation>字体大小</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsAppearance.cpp" line="186"/>
        <source>Text Editor</source>
        <translation>文本编辑器</translation>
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
        <translation>构建时间:</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="362"/>
        <source>Copy Build Information</source>
        <translation>复制构建信息</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="369"/>
        <source>Build Information</source>
        <translation>构建信息</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::ChoosePage</name>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="406"/>
        <source>Choose a guide</source>
        <translation>选择一个指南</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="407"/>
        <source>Pick a topic if you want to learn the basics first.</source>
        <translation>如果您想先学习基础知识，请选择一个主题。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="409"/>
        <source>Generate a new Key Pair</source>
        <translation>生成新的密钥对</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="410"/>
        <source>Learn how to create your own key pairs.</source>
        <translation>学习如何创建自己的密钥对。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="413"/>
        <source>Text operations</source>
        <translation>文本操作</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="414"/>
        <source>Learn how to encrypt, decrypt, sign, and verify text messages.</source>
        <translation>学习如何加密、解密、签名和验证文本消息。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="417"/>
        <source>File operations</source>
        <translation>文件操作</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="418"/>
        <source>Learn how to encrypt, decrypt, sign, and verify files securely.</source>
        <translation>学习如何安全地加密、解密、签名和验证文件。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="421"/>
        <source>View key pair information</source>
        <translation>查看密钥对信息</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="422"/>
        <source>Learn how to inspect key details, user IDs, fingerprints, and key capabilities.</source>
        <translation>学习如何检查密钥详情、用户 ID、指纹和密钥功能。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="426"/>
        <source>You can also skip these guides and start using GpgFrontend directly.</source>
        <translation>您也可以跳过这些指南，直接开始使用 GpgFrontend。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="418"/>
        <source>Pick a topic to learn the basics first.</source>
        <translation>请选择一个主题，先了解基础知识。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="420"/>
        <source>Generate Your First Key Pair</source>
        <translation>生成您的第一个密钥对</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="421"/>
        <source>Make the key you need to encrypt and sign.</source>
        <translation>创建加密和签名所需的密钥。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="424"/>
        <source>Encrypting Files</source>
        <translation>加密文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="425"/>
        <source>Encrypt, decrypt, sign and check files and folders.</source>
        <translation>加密、解密、签名和验证文件及文件夹。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="427"/>
        <source>Encrypting Text Messages</source>
        <translation>加密文本消息</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="428"/>
        <source>Encrypt, decrypt, sign and check text.</source>
        <translation>加密、解密、签名和验证文本。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="431"/>
        <source>Import/Export Keys</source>
        <translation>导入/导出密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="432"/>
        <source>Share your public key, and back up your keys.</source>
        <translation>分享您的公钥，并备份您的密钥。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="435"/>
        <source>Using Smart Cards (YubiKey, etc.)</source>
        <translation>使用智能卡（YubiKey 等）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="436"/>
        <source>Keep your private key on a hardware card.</source>
        <translation>将私钥保存在硬件卡中。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="439"/>
        <source>You can skip this page.</source>
        <translation>您可以跳过此页面。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::ConclusionPage</name>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="468"/>
        <source>Ready to use</source>
        <translation>准备使用</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="470"/>
        <source>GpgFrontend is ready. You can adjust these options before finishing.</source>
        <translation>GpgFrontend 已准备就绪。您可以在完成前调整这些选项。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="474"/>
        <source>Contact and feedback</source>
        <translation>联系与反馈</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="475"/>
        <source>Report issues, ask questions, or send feedback to help improve GpgFrontend.</source>
        <translation>报告问题、提问或发送反馈以帮助改进 GpgFrontend。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="479"/>
        <source>Submit an issue on GitHub</source>
        <translation>在 GitHub 上提交问题</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="480"/>
        <source>Use GitHub issues if you want to report a bug or track a technical problem.</source>
        <translation>如果您想报告错误或跟踪技术问题，请使用 GitHub 问题。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="485"/>
        <source>Don&apos;t show this setup wizard again</source>
        <translation>不再显示本设置向导</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="484"/>
        <source>Check for updates automatically, once a day</source>
        <translation>每天自动检查一次更新</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="482"/>
        <source>GpgFrontend is ready. You can change these options before you finish.</source>
        <translation>GpgFrontend 已准备就绪。您可以在完成前更改这些选项。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::CopyableLabel</name>
    <message>
        <location filename="../../../../src/ui/widgets/CopyableLabel.cpp" line="56"/>
        <source>Click to copy</source>
        <translation>点击复制</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/CopyableLabel.cpp" line="79"/>
        <source>Copied to clipboard</source>
        <translation>已复制到剪贴板</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::DocViewerDialog</name>
    <message>
        <location filename="../../../../src/ui/dialog/DocViewerDialog.cpp" line="93"/>
        <source>Document Preview</source>
        <translation>文档预览</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/DocViewerDialog.cpp" line="94"/>
        <source>Document Preview — %1</source>
        <translation>文档预览 — %1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/DocViewerDialog.cpp" line="125"/>
        <source>Zoom out</source>
        <translation>缩小</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/DocViewerDialog.cpp" line="128"/>
        <source>Zoom in</source>
        <translation>放大</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/DocViewerDialog.cpp" line="131"/>
        <source>Fit to window</source>
        <translation>适应窗口</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/DocViewerDialog.cpp" line="134"/>
        <source>Actual size (100%)</source>
        <translation>实际大小 (100%)</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::EditorEmptyView</name>
    <message>
        <location filename="../../../../src/ui/widgets/EditorEmptyView.cpp" line="153"/>
        <source>No open documents</source>
        <translation>没有打开的文档</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/EditorEmptyView.cpp" line="160"/>
        <source>Start a new document or open one.</source>
        <translation>新建文档或打开一个文档。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/EditorEmptyView.cpp" line="205"/>
        <source>New Text</source>
        <translation>新建文本</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/EditorEmptyView.cpp" line="223"/>
        <source>Open File...</source>
        <translation>打开文件...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/EditorEmptyView.cpp" line="224"/>
        <source>Open a file in a tab</source>
        <translation>在标签页中打开文件</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::EditorTabBar</name>
    <message>
        <location filename="../../../../src/ui/widgets/EditorTabBar.cpp" line="140"/>
        <source>Close</source>
        <translation>关闭</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::EncryptBlockReason</name>
    <message>
        <location filename="../../../../src/ui/main_window/EncryptBlockReason.cpp" line="73"/>
        <source>The key of %1 is DSA or RSA under 2048 bits, which this engine refuses to use (RFC 9580).</source>
        <translation>%1 的密钥是低于 2048 位的 DSA 或 RSA，本引擎拒绝使用（RFC 9580）。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/EncryptBlockReason.cpp" line="87"/>
        <source>The encryption subkey of %1 is ElGamal or Brainpool, which this engine cannot encrypt to.</source>
        <translation>%1 的加密子密钥是 ElGamal 或 Brainpool，本引擎无法向其加密。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/EncryptBlockReason.cpp" line="103"/>
        <source>The key group %1 holds a key that is missing or cannot be encrypted to.</source>
        <translation>密钥组 %1 中包含一个缺失或无法用于加密的密钥。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/EncryptBlockReason.cpp" line="111"/>
        <source>The key of %1 has been revoked.</source>
        <translation>%1 的密钥已被吊销。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/EncryptBlockReason.cpp" line="117"/>
        <source>The key of %1 expired on %2.</source>
        <translation>%1 的密钥已于 %2 过期。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/EncryptBlockReason.cpp" line="136"/>
        <source>The key of %1 has no subkey that can encrypt.</source>
        <translation>%1 的密钥没有可用于加密的子密钥。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/EncryptBlockReason.cpp" line="145"/>
        <source>The encryption subkey of %1 expired on %2.</source>
        <translation>%1 的加密子密钥已于 %2 过期。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/EncryptBlockReason.cpp" line="151"/>
        <source>The encryption subkey of %1 has been revoked or disabled.</source>
        <translation>%1 的加密子密钥已被吊销或禁用。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::EncryptionKeysPicker</name>
    <message>
        <location filename="../../../../src/ui/dialog/KeysPicker.cpp" line="171"/>
        <source>Select Encryption Key(s)</source>
        <translation>选择加密密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeysPicker.cpp" line="172"/>
        <source>Choose Encryption Key(s) or Subkey(s)</source>
        <translation>选择加密密钥或子密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeysPicker.cpp" line="173"/>
        <source>Select the recipient key(s) or specific encryption subkey(s) to use for this operation. Expand a key to choose a particular subkey.</source>
        <translation>请选择用于此操作的接收者密钥或特定加密子密钥。展开密钥以选择特定子密钥。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeysPicker.cpp" line="176"/>
        <source>Confirm</source>
        <translation>确认</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeysPicker.cpp" line="176"/>
        <source>Cancel</source>
        <translation>取消</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeysPicker.cpp" line="176"/>
        <source>No Key Selected</source>
        <translation>未选择密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeysPicker.cpp" line="177"/>
        <source>Please select at least one encryption key or subkey.</source>
        <translation>请至少选择一个加密密钥或子密钥。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::ExpiryPicker</name>
    <message>
        <location filename="../../../../src/ui/widgets/ExpiryPicker.cpp" line="47"/>
        <source>Custom date</source>
        <translation>自定义日期</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::ExportKey</name>
    <message>
        <location filename="../../../../src/ui/function/ExportKey.cpp" line="116"/>
        <source>Unknown Error</source>
        <translation>未知错误</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ExportKey.cpp" line="117"/>
        <source>Caught unknown error while exporting the key.</source>
        <translation>导出密钥时遇到未知错误。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ExportKey.cpp" line="135"/>
        <source>Export Key To File</source>
        <translation>导出密钥到文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ExportKey.cpp" line="136"/>
        <source>Key Files</source>
        <translation>密钥文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ExportKey.cpp" line="142"/>
        <source>Export Error</source>
        <translation>导出错误</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ExportKey.cpp" line="143"/>
        <source>Couldn&apos;t open %1 for writing</source>
        <translation>无法打开 %1 进行写入</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ExportKey.cpp" line="148"/>
        <source>Export Successful</source>
        <translation>导出成功</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ExportKey.cpp" line="149"/>
        <source>The key has been successfully exported to %1.</source>
        <translation>密钥已成功导出到 %1。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ExportKey.cpp" line="163"/>
        <location filename="../../../../src/ui/function/ExportKey.cpp" line="185"/>
        <source>WARNING: You are about to export your</source>
        <translation>警告：您即将导出您的</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ExportKey.cpp" line="164"/>
        <location filename="../../../../src/ui/function/ExportKey.cpp" line="186"/>
        <source>PRIVATE KEY</source>
        <translation>私钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ExportKey.cpp" line="165"/>
        <source>This is NOT your Public Key, so &lt;b&gt;DO NOT&lt;/b&gt; share it with anyone.</source>
        <translation>这不是您的公钥，因此&lt;b&gt;切勿&lt;/b&gt;将其分享给任何人。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ExportKey.cpp" line="168"/>
        <source>You are exporting a &lt;b&gt;minimum size&lt;/b&gt; private key, which removes all signatures except for the latest self-signatures.</source>
        <translation>您正在导出一个&lt;b&gt;最小尺寸&lt;/b&gt;的私钥，该操作会移除除最新自签名以外的所有签名。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ExportKey.cpp" line="170"/>
        <source>Do you &lt;b&gt;REALLY&lt;/b&gt; want to proceed?</source>
        <translation>您&lt;b&gt;真的&lt;/b&gt;要继续吗？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ExportKey.cpp" line="173"/>
        <source>Exporting Short Private Key</source>
        <translation>导出精简私钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ExportKey.cpp" line="187"/>
        <source>This operation will export your &lt;b&gt;private key&lt;/b&gt;, including both the main key and all subkeys, into an external file. This key is extremely sensitive, and anyone with access to it can impersonate you. DO NOT share this file with anyone!</source>
        <translation>此操作将导出您的&lt;b&gt;私钥&lt;/b&gt;，包括主密钥和所有子密钥，到一个外部文件中。此密钥极其敏感，任何拥有它的人都可以冒充您。请勿与任何人分享此文件！</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ExportKey.cpp" line="193"/>
        <source>Are you &lt;b&gt;ABSOLUTELY SURE&lt;/b&gt; you want to proceed?</source>
        <translation>您&lt;b&gt;绝对确定&lt;/b&gt;要继续吗？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ExportKey.cpp" line="195"/>
        <source>Exporting Private Key</source>
        <translation>导出私钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ExportKey.cpp" line="172"/>
        <source>Nothing was exported, so no file was saved. The key may have no part that could be exported this way.</source>
        <translation>未导出任何内容，因此未保存文件。该密钥可能没有可通过此方式导出的部分。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::ExportKeyPackageDialog</name>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="78"/>
        <source>Export key package</source>
        <translation>导出密钥包</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="133"/>
        <source>Check which keys go into the package, and whether their private keys go with them.</source>
        <translation>检查哪些密钥会放入密钥包，以及是否同时包含它们的私钥。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="149"/>
        <source>Only export keys with a private key</source>
        <translation>仅导出带私钥的密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="155"/>
        <source>Include private keys</source>
        <translation>包含私钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="165"/>
        <source>Private keys let anyone who has this package, its key file and the PIN decrypt your messages and sign as you.</source>
        <translation>私钥会让任何拥有此密钥包、其密钥文件和 PIN 的人解密你的消息并以你的身份签名。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="194"/>
        <source>Keys to export</source>
        <translation>要导出的密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="227"/>
        <source>Name the package and choose where to save it. Its key file is saved beside it unless you choose another place, such as a separate drive.</source>
        <translation>为密钥包命名并选择保存位置。除非你选择其他位置（例如单独的驱动器），否则其密钥文件会保存在它旁边。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="237"/>
        <source>Package name</source>
        <translation>密钥包名称</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="245"/>
        <source>Generate name</source>
        <translation>生成名称</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="247"/>
        <source>Generate a package name</source>
        <translation>生成密钥包名称</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="263"/>
        <source>No location chosen yet</source>
        <translation>尚未选择位置</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="265"/>
        <source>Browse...</source>
        <translation>浏览...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="272"/>
        <source>Save to</source>
        <translation>保存到</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="272"/>
        <source>Choose where to save the key package</source>
        <translation>选择密钥包的保存位置</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="274"/>
        <source>Key file</source>
        <translation>密钥文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="274"/>
        <source>Choose where to save the key file</source>
        <translation>选择密钥文件的保存位置</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="281"/>
        <source>Keep next to the package</source>
        <translation>与密钥包放在一起</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="338"/>
        <source>Choose a PIN to protect the key file. Importing needs the package, the key file and this PIN, and the PIN cannot be recovered.</source>
        <translation>选择 PIN 以保护密钥文件。导入时需要密钥包、密钥文件和此 PIN，且 PIN 无法找回。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="357"/>
        <source>PIN to protect the key file</source>
        <translation>用于保护密钥文件的 PIN</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="469"/>
        <source>Save Key File</source>
        <translation>保存密钥文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="470"/>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="512"/>
        <source>All Files</source>
        <translation>所有文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="509"/>
        <source>Export Key Package</source>
        <translation>导出密钥包</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="512"/>
        <source>Key Package</source>
        <translation>密钥包</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="542"/>
        <source>Saved beside the package.</source>
        <translation>保存在密钥包旁边。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="543"/>
        <source>Saved in a place of its own.</source>
        <translation>保存在单独的位置。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="573"/>
        <source>Replace File?</source>
        <translation>替换文件？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="574"/>
        <source>%1 already exists. Do you want to replace it?</source>
        <translation>%1 已存在。是否要替换它？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="608"/>
        <source>Exporting</source>
        <translation>正在导出</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="631"/>
        <source>Export Failed</source>
        <translation>导出失败</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="632"/>
        <source>The key package could not be written.</source>
        <translation>无法写入密钥包。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="635"/>
        <source>Check that both folders still exist and can be written to, then try again. Your choices are kept.</source>
        <translation>请检查两个文件夹是否仍然存在且可写入，然后重试。您的选择已保留。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="650"/>
        <source>Key Package Exported</source>
        <translation>密钥包已导出</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="651"/>
        <source>The key package and its key file have been saved.</source>
        <translation>密钥包及其密钥文件已保存。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="653"/>
        <source>Keep the key file and the PIN apart from the package, and delete both files once the transfer is done.</source>
        <translation>请将密钥文件和 PIN 与密钥包分开保管，并在传输完成后删除这两个文件。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="655"/>
        <source>Done</source>
        <translation>完成</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="656"/>
        <source>Show in Folder</source>
        <translation>在文件夹中显示</translation>
    </message>
    <message>
        <source>Export Key Package Passphrase</source>
        <translation type="vanished">导出密钥包口令</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="470"/>
        <source>Key File</source>
        <translation>密钥文件</translation>
    </message>
    <message>
        <source>Error</source>
        <translation type="vanished">错误</translation>
    </message>
    <message>
        <source>Forbidden</source>
        <translation type="vanished">禁止</translation>
    </message>
    <message>
        <source>Please select an output path before exporting.</source>
        <translation type="vanished">导出前请选择输出路径。</translation>
    </message>
    <message>
        <source>Please generate a password to protect your key before exporting, it is very important. Don&apos;t forget to back up your password in a safe place.</source>
        <translation type="vanished">请在导出前生成密码以保护您的密钥，这非常重要。不要忘记在安全的地方备份您的密码。</translation>
    </message>
    <message>
        <source>No key is suitable to export.</source>
        <translation type="vanished">没有适合导出的密钥。</translation>
    </message>
    <message>
        <source>Enter PIN</source>
        <translation type="vanished">输入PIN</translation>
    </message>
    <message>
        <source>Please enter PIN to protect the Key:</source>
        <translation type="vanished">请输入PIN以保护密钥:</translation>
    </message>
    <message>
        <source>Generating</source>
        <translation type="vanished">生成中</translation>
    </message>
    <message>
        <source>Success</source>
        <translation type="vanished">成功</translation>
    </message>
    <message>
        <source>But the key file cannot be leaked under any circumstances. Please delete the Key Package and key file as soon as possible after completing the transfer operation.</source>
        <translation type="vanished">但密钥文件在任何情况下都不能泄露。请在完成传输操作后尽快删除密钥包和密钥文件。</translation>
    </message>
    <message>
        <source>The Key Package has been successfully generated and has been protected by encryption algorithms(AES-256-GCM). You can safely transfer your Key Package.</source>
        <translation type="vanished">密钥包已成功生成，并已受加密算法 (AES-256-GCM) 保护。您可以安全地传输您的密钥包。</translation>
    </message>
    <message>
        <source>Key Package Name</source>
        <translation type="vanished">密钥包名称</translation>
    </message>
    <message>
        <source>Output Path</source>
        <translation type="vanished">输出路径</translation>
    </message>
    <message>
        <source>Passphrase</source>
        <translation type="vanished">口令</translation>
    </message>
    <message>
        <source>Tips: You can use Key Package to safely and conveniently transfer your public and private keys between devices.</source>
        <translation type="vanished">提示：您可以使用密钥包在设备之间安全方便地传输您的公钥和私钥。</translation>
    </message>
    <message>
        <source>Generate and Save Passphrase</source>
        <translation type="vanished">生成并保存口令</translation>
    </message>
    <message>
        <source>Generate Key Package Name</source>
        <translation type="vanished">生成密钥包名称</translation>
    </message>
    <message>
        <source>Select Output Path</source>
        <translation type="vanished">选择输出路径</translation>
    </message>
    <message>
        <source>Include secret key (Think twice before acting)</source>
        <translation type="vanished">包含私钥（勾选前请三思）</translation>
    </message>
    <message>
        <source>Exclude keys that do not have a private key</source>
        <translation type="vanished">排除没有私钥的密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ExportKeyPackageDialog.cpp" line="88"/>
        <source>Export As Key Package</source>
        <translation>导出为密钥包</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::FileOperaOutcome</name>
    <message>
        <location filename="../../../../src/ui/main_window/FileOperaOutcome.cpp" line="49"/>
        <source>The staged output to save was missing.</source>
        <translation>待保存的暂存输出不存在。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/FileOperaOutcome.cpp" line="53"/>
        <source>The existing file could not be moved aside to be replaced.</source>
        <translation>无法移开已有文件以便替换。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/FileOperaOutcome.cpp" line="58"/>
        <source>The output could not be moved into place.</source>
        <translation>无法将输出移动到目标位置。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/FileOperaOutcome.cpp" line="66"/>
        <source>The staged output could not be removed.</source>
        <translation>无法删除暂存输出。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/FileOperaOutcome.cpp" line="106"/>
        <source>The output could not be moved into place, and the file it was to replace could not be put back. That file is kept in the same folder under a hidden name: its own name with a dot before it, and &quot;.gpgfrontend.backup.&quot; and a random suffix after it.</source>
        <translation>输出无法移动到目标位置，且其原本要替换的文件也无法放回。该文件仍以隐藏名称保留在同一文件夹中：在原文件名前加一个点，并在其后加上“.gpgfrontend.backup.”和随机后缀。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::FilePage</name>
    <message>
        <source>Show Hidden Files</source>
        <translation type="vanished">显示隐藏文件</translation>
    </message>
    <message>
        <source>Show System Files</source>
        <translation type="vanished">显示系统文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePage.cpp" line="165"/>
        <source>Use ASCII Armor</source>
        <translation>使用 ASCII 封装</translation>
    </message>
    <message>
        <source>Use ASCII armored output for file operations.</source>
        <translation type="vanished">文件操作时使用 ASCII 封装输出。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePage.cpp" line="109"/>
        <source>New Folder</source>
        <translation>新建文件夹</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePage.cpp" line="110"/>
        <source>Create a new folder in the current folder.</source>
        <translation>在当前文件夹中创建新文件夹。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePage.cpp" line="116"/>
        <source>New Empty File</source>
        <translation>新建空文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePage.cpp" line="117"/>
        <source>Create an empty file in the current folder.</source>
        <translation>在当前文件夹中创建空文件。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePage.cpp" line="130"/>
        <source>Show</source>
        <translation>显示</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePage.cpp" line="132"/>
        <source>Choose what the file list shows.</source>
        <translation>选择文件列表显示的内容。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePage.cpp" line="135"/>
        <source>Hidden Files</source>
        <translation>隐藏文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePage.cpp" line="138"/>
        <source>List files and folders whose name starts with a dot.</source>
        <translation>列出名称以点开头的文件和文件夹。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePage.cpp" line="143"/>
        <source>System Files</source>
        <translation>系统文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePage.cpp" line="146"/>
        <source>List system files such as devices and sockets.</source>
        <translation>列出系统文件，如设备和套接字。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePage.cpp" line="151"/>
        <source>Type Column</source>
        <translation>类型列</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePage.cpp" line="153"/>
        <source>Show the file type as its own column.</source>
        <translation>将文件类型显示为单独的列。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePage.cpp" line="167"/>
        <source>Write the result of encrypting or signing as printable text (.asc) instead of binary.</source>
        <translation>将加密或签名结果保存为可打印文本（.asc）而非二进制格式。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePage.cpp" line="207"/>
        <source>Batch mode is enabled. No file is selected.</source>
        <translation>批量模式已启用。未选择文件。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePage.cpp" line="208"/>
        <location filename="../../../../src/ui/widgets/FilePage.cpp" line="227"/>
        <location filename="../../../../src/ui/widgets/FilePage.cpp" line="266"/>
        <source>Enable batch mode to select multiple files.</source>
        <translation>启用批量模式以选择多个文件。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePage.cpp" line="213"/>
        <source>%1 item(s) selected.</source>
        <translation>%1 个项目被选中。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePage.cpp" line="226"/>
        <source>Batch mode is enabled. Multiple files can be selected.</source>
        <translation>批量模式已启用。可以选择多个文件。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePage.cpp" line="236"/>
        <source>Filter</source>
        <translation>筛选</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePage.cpp" line="238"/>
        <source>List only the files and folders whose name contains this text. The filter applies to the current folder and is cleared when you open another one.</source>
        <translation>仅列出名称包含此文本的文件和文件夹。筛选器仅适用于当前文件夹，打开其他文件夹时将被清除。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePage.cpp" line="259"/>
        <source>Go to the parent folder (Backspace)</source>
        <translation>转到父文件夹 (Backspace)</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePage.cpp" line="260"/>
        <source>Read this folder from disk again</source>
        <translation>重新从磁盘读取此文件夹</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePage.cpp" line="262"/>
        <source>Go to a mounted volume or removable drive</source>
        <translation>转到已挂载的卷或可移动驱动器</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePage.cpp" line="264"/>
        <source>Create items and choose what the list shows</source>
        <translation>创建项目并选择列表显示内容</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePage.cpp" line="294"/>
        <source>Entries listed in this folder, and how many of them are selected. Entries hidden by the filter are not counted.</source>
        <translation>此文件夹中列出的条目，以及其中有多少被选中。被过滤器隐藏的条目不计入。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePage.cpp" line="297"/>
        <source>Space still available on the volume holding this folder.</source>
        <translation>此卷上剩余空间</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePage.cpp" line="432"/>
        <source>Profile Workspace</source>
        <translation>配置文件工作区</translation>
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
        <translation>%1 已选择</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePage.cpp" line="497"/>
        <source>%1 free</source>
        <translation>剩余 %1</translation>
    </message>
    <message>
        <source>Type a folder path, e.g. ~/Documents</source>
        <translation type="vanished">输入文件夹路径，例如 ~/Documents</translation>
    </message>
    <message>
        <source>Go to Parent Directory</source>
        <translation type="vanished">转到父目录</translation>
    </message>
    <message>
        <source>Refresh</source>
        <translation type="vanished">刷新</translation>
    </message>
    <message>
        <source>Create New Directory</source>
        <translation type="vanished">创建新文件夹</translation>
    </message>
    <message>
        <source>Mounted Volumes</source>
        <translation type="vanished">已挂载的卷</translation>
    </message>
    <message>
        <source>File View Options</source>
        <translation type="vanished">文件视图选项</translation>
    </message>
    <message>
        <source>Enable Batch Mode</source>
        <translation type="vanished">启用批量模式</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePage.cpp" line="316"/>
        <source>The folder does not exist or cannot be opened.</source>
        <translation>文件夹不存在或无法打开。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePage.cpp" line="465"/>
        <source>No Available Volumes</source>
        <translation>无可用卷</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePage.cpp" line="69"/>
        <source>%1  ·  %2% used  ·  %3</source>
        <translation>%1  ·  %2% 已使用  ·  %3</translation>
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
            <numerusform>%n 个项目被选中。</numerusform>
        </translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::FilePathBar</name>
    <message>
        <location filename="../../../../src/ui/widgets/FilePathBar.cpp" line="134"/>
        <source>Type a folder path, e.g. ~/Documents</source>
        <translation>输入文件夹路径，例如 ~/Documents</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePathBar.cpp" line="136"/>
        <source>Type a folder path and press Enter. &quot;~&quot; stands for your home folder, and a relative path is resolved against the current one. Press Escape to go back to the path buttons.</source>
        <translation>输入文件夹路径并按 Enter。&quot;~&quot; 代表您的主文件夹，相对路径将基于当前路径解析。按 Escape 返回路径按钮。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePathBar.cpp" line="162"/>
        <source>Click a folder in the path to go there, or click the edit button to type a path (Ctrl+L).</source>
        <translation>点击路径中的文件夹可跳转，或点击编辑按钮输入路径 (Ctrl+L)。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePathBar.cpp" line="418"/>
        <source>Type a path instead (Ctrl+L)</source>
        <translation>改为输入路径 (Ctrl+L)</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePathBar.cpp" line="438"/>
        <source>Show parent folders</source>
        <translation>显示父文件夹</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePathBar.cpp" line="90"/>
        <source>Home</source>
        <translation>家目录</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::FileSystemItemNameDialog</name>
    <message>
        <location filename="../../../../src/ui/dialog/FileSystemItemNameDialog.cpp" line="68"/>
        <source>Rename Folder</source>
        <translation>重命名文件夹</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/FileSystemItemNameDialog.cpp" line="68"/>
        <source>Rename File</source>
        <translation>重命名文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/FileSystemItemNameDialog.cpp" line="70"/>
        <source>New Folder</source>
        <translation>新文件夹</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/FileSystemItemNameDialog.cpp" line="70"/>
        <source>New File</source>
        <translation>新文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/FileSystemItemNameDialog.cpp" line="81"/>
        <source>Rename this folder</source>
        <translation>重命名此文件夹</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/FileSystemItemNameDialog.cpp" line="81"/>
        <source>Rename this file</source>
        <translation>重命名此文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/FileSystemItemNameDialog.cpp" line="84"/>
        <source>Create a new folder</source>
        <translation>创建新文件夹</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/FileSystemItemNameDialog.cpp" line="84"/>
        <source>Create a new empty file</source>
        <translation>创建新空文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/FileSystemItemNameDialog.cpp" line="97"/>
        <source>Location: %1</source>
        <translation>位置: %1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/FileSystemItemNameDialog.cpp" line="101"/>
        <source>Folder name</source>
        <translation>文件夹名称</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/FileSystemItemNameDialog.cpp" line="102"/>
        <source>File name, e.g. notes.txt</source>
        <translation>文件名称，例如 notes.txt</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/FileSystemItemNameDialog.cpp" line="109"/>
        <source>Name:</source>
        <translation>名称:</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/FileSystemItemNameDialog.cpp" line="115"/>
        <source>Create</source>
        <translation>创建</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/FileSystemItemNameDialog.cpp" line="115"/>
        <source>Rename</source>
        <translation>重命名</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/FileSystemItemNameDialog.cpp" line="184"/>
        <source>Enter a folder name.</source>
        <translation>输入文件夹名称。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/FileSystemItemNameDialog.cpp" line="184"/>
        <source>Enter a file name.</source>
        <translation>输入文件名称。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/FileSystemItemNameDialog.cpp" line="187"/>
        <source>This name is reserved.</source>
        <translation>此名称已被保留。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/FileSystemItemNameDialog.cpp" line="190"/>
        <source>The name must not contain path separators.</source>
        <translation>名称不能包含路径分隔符。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/FileSystemItemNameDialog.cpp" line="193"/>
        <source>This name is reserved by the operating system.</source>
        <translation>此名称被操作系统保留。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/FileSystemItemNameDialog.cpp" line="196"/>
        <source>Enter a name different from the current one.</source>
        <translation>请输入一个与当前名称不同的名称。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/FileSystemItemNameDialog.cpp" line="199"/>
        <source>A file or folder with this name already exists.</source>
        <translation>具有此名称的文件或文件夹已存在。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/FileSystemItemNameDialog.cpp" line="203"/>
        <source>The folder will be renamed in place.</source>
        <translation>文件夹将在原位重命名。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/FileSystemItemNameDialog.cpp" line="204"/>
        <source>The file will be renamed in place.</source>
        <translation>文件将在原位重命名。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/FileSystemItemNameDialog.cpp" line="210"/>
        <source>The folder will be created in the selected location.</source>
        <translation>文件夹将在选定位置创建。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/FileSystemItemNameDialog.cpp" line="211"/>
        <source>An empty file will be created in the selected location.</source>
        <translation>空文件将在选定位置创建。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/FileSystemItemNameDialog.cpp" line="199"/>
        <source>The name must not contain &lt; &gt; : &quot; | ? * or end in a dot or a space.</source>
        <translation>名称不能包含 &lt; &gt; : &quot; | ? *，也不能以点或空格结尾。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::FileTreeItemDelegate</name>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeItemDelegate.cpp" line="110"/>
        <source>SIG</source>
        <extracomment>Badge on a detached OpenPGP signature file. Keep it to about three characters.</extracomment>
        <translation>签名</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeItemDelegate.cpp" line="113"/>
        <source>ENC</source>
        <translation>加密</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeItemDelegate.cpp" line="186"/>
        <source>Detached OpenPGP signature</source>
        <translation>分离式 OpenPGP 签名</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeItemDelegate.cpp" line="190"/>
        <source>Encrypted or armored OpenPGP file</source>
        <translation>加密或装甲 OpenPGP 文件</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::FileTreeView</name>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="591"/>
        <source>Rename</source>
        <translation>改名</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="575"/>
        <source>Open</source>
        <translation>打开</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="605"/>
        <source>Calculate Hash</source>
        <translation>计算哈希</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="627"/>
        <source>Compress...</source>
        <translation>压缩...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="328"/>
        <source>Unable to Open File</source>
        <translation>无法打开文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="253"/>
        <source>This folder cannot be opened</source>
        <translation>此文件夹无法打开。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="255"/>
        <source>No file matches &quot;%1&quot;</source>
        <translation>没有与“%1”匹配的文件。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="256"/>
        <source>This folder is empty</source>
        <translation>此文件夹为空。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="329"/>
        <source>The file cannot be read.</source>
        <translation>文件无法读取。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="339"/>
        <source>Unable to Open Folder</source>
        <translation>无法打开文件夹</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="340"/>
        <source>The folder cannot be opened. Please check permissions.</source>
        <translation>文件夹无法打开。请检查权限。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="388"/>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="597"/>
        <source>Move to Trash</source>
        <translation>移到垃圾箱</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="390"/>
        <source>Move &quot;%1&quot; to Trash?</source>
        <translation>将 &quot;%1&quot; 移到垃圾箱？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="391"/>
        <source>Move %1 selected items to Trash?</source>
        <translation>将 %1 个选中的项目移到垃圾箱？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="413"/>
        <source>Unable to Move to Trash</source>
        <translation>无法移到垃圾箱</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="415"/>
        <source>The item &quot;%1&quot; could not be moved to Trash.</source>
        <translation>项目 &quot;%1&quot; 无法移到垃圾箱。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="417"/>
        <source>%1 item(s) could not be moved to Trash.</source>
        <translation>%1 个项目无法移到垃圾箱。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="422"/>
        <source>Moved %1 item(s) to Trash.</source>
        <translation>已将 %1 个项目移到垃圾箱。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="445"/>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="453"/>
        <source>Unable to Create Folder</source>
        <translation>无法创建文件夹</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="446"/>
        <source>The target folder is not available.</source>
        <translation>目标文件夹不可用。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="454"/>
        <source>The folder could not be created. Please check permissions.</source>
        <translation>文件夹无法创建。请检查权限。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="462"/>
        <source>Created folder: %1</source>
        <translation>已创建文件夹：%1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="483"/>
        <source>Unable to Create File</source>
        <translation>无法创建文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="484"/>
        <source>The file could not be created. Please check permissions.</source>
        <translation>文件无法创建。请检查权限。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="498"/>
        <source>Created file: %1</source>
        <translation>已创建文件：%1</translation>
    </message>
    <message>
        <source>New name:</source>
        <translation type="vanished">新名称：</translation>
    </message>
    <message>
        <source>Invalid Name</source>
        <translation type="vanished">名称无效</translation>
    </message>
    <message>
        <source>The name must not contain path separators.</source>
        <translation type="vanished">名称不能包含路径分隔符。</translation>
    </message>
    <message>
        <source>Name Already Exists</source>
        <translation type="vanished">名称已存在</translation>
    </message>
    <message>
        <source>A file or folder with this name already exists.</source>
        <translation type="vanished">具有此名称的文件或文件夹已存在。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="555"/>
        <source>Unable to Rename</source>
        <translation>无法重命名</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="556"/>
        <source>The file or folder could not be renamed.</source>
        <translation>文件或文件夹无法重命名。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="562"/>
        <source>Renamed &quot;%1&quot; to &quot;%2&quot;.</source>
        <translation>已将 &quot;%1&quot; 重命名为 &quot;%2&quot;。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="577"/>
        <source>Open the file in a GpgFrontend editor tab (Enter).</source>
        <translation>在 GpgFrontend 编辑器标签页中打开该文件（Enter）。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="584"/>
        <source>Open with Default Application</source>
        <translation>使用默认应用程序打开</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="586"/>
        <source>Hand the item to the application your system uses for it.</source>
        <translation>将该项目交给系统默认用于打开它的应用程序。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="592"/>
        <source>Give the item a new name (F2).</source>
        <translation>为该项目指定新名称（F2）。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="599"/>
        <source>Move the selected items to the system Trash, where they can still be recovered (Delete).</source>
        <translation>将选中的项目移到系统回收站，之后仍可恢复（Delete）。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="607"/>
        <source>Compute checksums of the file and show them on the information board, to compare it against a published value.</source>
        <translation>计算文件的校验和，并将其显示在信息板上，以便与已公布的值进行比较。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="613"/>
        <source>Folder</source>
        <translation>文件夹</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="615"/>
        <source>Create a new folder inside the selected folder.</source>
        <translation>在选中的文件夹内新建文件夹。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="620"/>
        <source>Empty File</source>
        <translation>空文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="622"/>
        <source>Create an empty file inside the selected folder.</source>
        <translation>在选中的文件夹内新建空文件。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="631"/>
        <source>Copy Path</source>
        <translation>复制路径</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="633"/>
        <source>Copy the full path of the selected items to the clipboard.</source>
        <translation>将选中项目的完整路径复制到剪贴板。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="638"/>
        <source>Refresh</source>
        <translation>刷新</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="639"/>
        <source>Read this folder from disk again.</source>
        <translation>从磁盘重新读取此文件夹。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="643"/>
        <source>New</source>
        <translation>新建</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="646"/>
        <source>Create a new item in the current folder.</source>
        <translation>在当前文件夹中新建项目。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="755"/>
        <source>Calculating</source>
        <translation>计算中</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="774"/>
        <source>File Hash Information</source>
        <translation>文件哈希信息</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="828"/>
        <source>Batch mode is enabled. Use Ctrl or Shift to select multiple items.</source>
        <translation>批量模式已启用。使用 Ctrl 或 Shift 选择多个项目。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="987"/>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="995"/>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1025"/>
        <source>Move Failed</source>
        <translation>移动失败</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="988"/>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1181"/>
        <source>A file or folder named &quot;%1&quot; already exists in the target folder.</source>
        <translation>名为 &quot;%1&quot; 的文件或文件夹已在目标文件夹中存在。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="996"/>
        <source>Unable to move &quot;%1&quot;.

The target may be on another volume, or you may not have sufficient permissions.</source>
        <translation>无法移动 &quot;%1&quot;。

目标可能在另一个卷上，或者您可能没有足够的权限。</translation>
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
        <translation>复制失败</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1026"/>
        <source>The target folder is not writable.</source>
        <translation>目标文件夹不可写。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1049"/>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1072"/>
        <source>The source and target folder are the same.</source>
        <translation>源文件夹和目标文件夹相同。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1073"/>
        <source>Cannot put &quot;%1&quot; into itself or one of its subfolders.</source>
        <translation>无法将 &quot;%1&quot; 放入其自身或其子文件夹中。</translation>
    </message>
    <message>
        <source>Cannot move &quot;%1&quot; into itself or one of its subfolders.</source>
        <translation type="vanished">无法将 &quot;%1&quot; 移动到其自身或其子文件夹中。</translation>
    </message>
    <message>
        <source>Cannot copy &quot;%1&quot; into itself or one of its subfolders.</source>
        <translation type="vanished">无法将 &quot;%1&quot; 复制到其自身或其子文件夹中。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1085"/>
        <source>Move Items</source>
        <translation>移动项目</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1088"/>
        <source>Move &quot;%1&quot; to &quot;%2&quot;?</source>
        <translation>将 &quot;%1&quot; 移动到 &quot;%2&quot;？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1090"/>
        <source>Move %1 items to &quot;%2&quot;?</source>
        <translation>将 %1 个项目移动到 &quot;%2&quot;？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1094"/>
        <source>Copy Items</source>
        <translation>复制项目</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1097"/>
        <source>Copy &quot;%1&quot; to &quot;%2&quot;?</source>
        <translation>将 &quot;%1&quot; 复制到 &quot;%2&quot;？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1099"/>
        <source>Copy %1 items to &quot;%2&quot;?</source>
        <translation>将 %1 个项目复制到 &quot;%2&quot;？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1104"/>
        <source>Move</source>
        <translation>移动</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1104"/>
        <source>Copy</source>
        <translation>复制</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1146"/>
        <source>Moved %1 item(s).</source>
        <translation>已移动 %1 个项目。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1147"/>
        <source>Copied %1 item(s).</source>
        <translation>已复制 %1 个项目。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1153"/>
        <source>Move Partially Completed</source>
        <translation>移动部分完成</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1154"/>
        <source>Copy Partially Completed</source>
        <translation>复制部分完成</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1156"/>
        <source>Some items could not be moved. Please check permissions or whether the target is on another volume.</source>
        <translation>某些项目无法移动。请检查权限或目标是否在另一个卷上。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1158"/>
        <source>Some items could not be copied. Please check permissions.</source>
        <translation>某些项目无法复制。请检查权限。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1195"/>
        <source>Unable to copy &quot;%1&quot;. Please check permissions.</source>
        <translation>无法复制 &quot;%1&quot;。请检查权限。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1204"/>
        <source>&quot;%1&quot; is not a regular file or folder.</source>
        <translation>&quot;%1&quot; 不是常规文件或文件夹。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1219"/>
        <source>The target folder &quot;%1&quot; already exists.</source>
        <translation>目标文件夹 &quot;%1&quot; 已存在。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1227"/>
        <source>Unable to create target folder &quot;%1&quot;.</source>
        <translation>无法创建目标文件夹 &quot;%1&quot;。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1252"/>
        <source>Unable to copy &quot;%1&quot;.</source>
        <translation>无法复制 &quot;%1&quot;。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1272"/>
        <source>Path copied to clipboard.</source>
        <translation>路径已复制到剪贴板。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1273"/>
        <source>%1 paths copied to clipboard.</source>
        <translation>%1 个路径已复制到剪贴板。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1284"/>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1302"/>
        <source>File list refreshed.</source>
        <translation>文件列表已刷新。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1292"/>
        <source>Unable to Refresh</source>
        <translation>无法刷新</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1293"/>
        <source>The current folder no longer exists or cannot be opened.</source>
        <translation>当前文件夹不存在或无法打开。</translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="416"/>
        <source>Move %n selected item(s) to Trash?</source>
        <translation>
            <numerusform>将 %n 个选中的项目移到垃圾箱？</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="442"/>
        <source>%n item(s) could not be moved to Trash.</source>
        <translation>
            <numerusform>%n 个项目无法移到垃圾箱。</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="447"/>
        <source>Moved %n item(s) to Trash.</source>
        <translation>
            <numerusform>已将 %n 个项目移到垃圾箱。</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1161"/>
        <source>Copying</source>
        <translation>正在复制</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1188"/>
        <source>... and %1 more.</source>
        <translation>... 以及另外 %1 个。</translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1202"/>
        <source>Moved %n item(s).</source>
        <translation>
            <numerusform>已移动 %n 个项目。</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="1203"/>
        <source>Copied %n item(s).</source>
        <translation>
            <numerusform>已复制 %n 个项目。</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/FileSystemItemRules.cpp" line="153"/>
        <source>&quot;%1&quot; is a link and was not copied.</source>
        <translation>&quot;%1&quot; 是链接，未复制。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/FileSystemItemRules.cpp" line="159"/>
        <source>&quot;%1&quot; is nested too deeply.</source>
        <translation>&quot;%1&quot; 嵌套层级过深。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/FileSystemItemRules.cpp" line="165"/>
        <source>&quot;%1&quot; already exists in the target folder.</source>
        <translation>目标文件夹中已存在 &quot;%1&quot;。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/FileSystemItemRules.cpp" line="190"/>
        <source>Unable to create the folder &quot;%1&quot;.</source>
        <translation>无法创建文件夹 &quot;%1&quot;。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::FindWidget</name>
    <message>
        <location filename="../../../../src/ui/widgets/FindWidget.cpp" line="47"/>
        <source>Find</source>
        <translation>查找</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FindWidget.cpp" line="51"/>
        <source>Find:</source>
        <translation>查找：</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::GRTTreeView</name>
    <message>
        <location filename="../../../../src/ui/widgets/GRTTreeView.cpp" line="103"/>
        <source>No runtime values published yet.</source>
        <translation>尚未发布任何运行时值。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/GRTTreeView.cpp" line="119"/>
        <source>Copy Key Path</source>
        <translation>复制密钥路径</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/GRTTreeView.cpp" line="125"/>
        <source>Copy Value</source>
        <translation>复制值</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/GRTTreeView.cpp" line="131"/>
        <source>Expand All</source>
        <translation>展开全部</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/GRTTreeView.cpp" line="132"/>
        <source>Collapse All</source>
        <translation>折叠全部</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::GeneralTab</name>
    <message>
        <source>Clear gpg password cache when closing GpgFrontend.</source>
        <translation type="vanished">关闭 GpgFrontend 时清除 gpg 密码缓存。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGeneral.cpp" line="54"/>
        <source>Base</source>
        <translation>基本</translation>
    </message>
    <message>
        <source>Module Loading Policy:</source>
        <translation type="vanished">模块加载策略：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGeneral.cpp" line="57"/>
        <source>Only Integrated Modules</source>
        <translation>仅集成模块</translation>
    </message>
    <message>
        <source>All Modules</source>
        <translation type="vanished">所有模块</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGeneral.cpp" line="56"/>
        <source>Module Discovery:</source>
        <translation>模块发现：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGeneral.cpp" line="59"/>
        <source>Also Look For Modules I&apos;ve Added</source>
        <translation>也查找我添加的模块</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGeneral.cpp" line="61"/>
        <source>Disable</source>
        <translation>禁用</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGeneral.cpp" line="74"/>
        <source>Default Workspace As:</source>
        <translation>默认工作空间为</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGeneral.cpp" line="75"/>
        <source>File Panel</source>
        <translation>文件面板</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGeneral.cpp" line="76"/>
        <source>Text Editor</source>
        <translation>文本编辑器</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGeneral.cpp" line="82"/>
        <source>File Panel Opens At:</source>
        <translation>文件面板打开位置</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGeneral.cpp" line="93"/>
        <source>Allow only one checked key in the key list.</source>
        <translation>密钥列表中只允许选中一个密钥。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGeneral.cpp" line="95"/>
        <source>Checking a key unchecks the others, so a recipient from an earlier message is not added to the next one by mistake.</source>
        <translation>选中一个密钥会取消选中其他密钥，从而避免将之前消息中的接收者误加到下一条消息。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGeneral.cpp" line="98"/>
        <source>Ask before encrypting to more than one recipient.</source>
        <translation>加密给多个接收者前询问。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGeneral.cpp" line="100"/>
        <source>Allow undoing encrypt, decrypt and other operations in the text editor.</source>
        <translation>允许在文本编辑器中撤销加密、解密及其他操作。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGeneral.cpp" line="103"/>
        <source>Undo keeps the previous text in memory. After encrypting, that is the plaintext.</source>
        <translation>撤销会将之前的文本保留在内存中。加密后，该文本即为明文。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGeneral.cpp" line="108"/>
        <source>Warn about keys expiring within:</source>
        <translation>密钥到期前警告天数:</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGeneral.cpp" line="109"/>
        <source> days</source>
        <translation> 天</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGeneral.cpp" line="187"/>
        <source>Profile Workspace</source>
        <translation>配置文件工作空间</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGeneral.cpp" line="193"/>
        <source>Home Folder</source>
        <translation>家目录</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGeneral.cpp" line="196"/>
        <source>Working Directory</source>
        <translation>工作目录</translation>
    </message>
    <message>
        <source>Use home path as the default path for FilePanel</source>
        <translation type="vanished">使用家目录作为文件面板的默认目录</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGeneral.cpp" line="85"/>
        <source>Cache text editor contents.</source>
        <translation>缓存文本编辑器的内容。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGeneral.cpp" line="119"/>
        <source>System Default follows your operating system. Choose a language here to override it. GpgFrontend restarts automatically when you change it.</source>
        <translation>系统默认跟随你的操作系统。在此选择一种语言即可覆盖它。更改后 GpgFrontend 会自动重启。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGeneral.cpp" line="72"/>
        <source>Operation</source>
        <translation>操作</translation>
    </message>
    <message>
        <source>Default Engine:</source>
        <translation type="vanished">默认引擎：</translation>
    </message>
    <message>
        <source>rPGP Password Cache TTL (minutes):</source>
        <translation type="vanished">rPGP 密码缓存 TTL（分钟）：</translation>
    </message>
    <message>
        <source> min</source>
        <translation type="vanished">分</translation>
    </message>
    <message>
        <source>Idle time the rPGP engine keeps an entered passphrase cached. The window is renewed each time the passphrase is used.</source>
        <translation type="vanished">rPGP 引擎缓存已输入口令的闲置时间。每次使用该口令时，计时将重新开始。</translation>
    </message>
    <message>
        <source>rPGP Password Cache Max TTL (minutes):</source>
        <translation type="vanished">rPGP 密码缓存最大 TTL（分钟）：</translation>
    </message>
    <message>
        <source>Absolute lifetime of a cached passphrase, measured from when it was first entered, regardless of use. Never shorter than the TTL.</source>
        <translation type="vanished">缓存口令的绝对有效期，从首次输入时开始计算，与使用情况无关。该时间不会短于 TTL。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGeneral.cpp" line="88"/>
        <source>Import files dropped on the Key List without confirmation.</source>
        <translation>未经确认，导入拖放到密钥列表中的文件。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGeneral.cpp" line="91"/>
        <source>Remember which keys are checked in the key list between restarts.</source>
        <translation>记住重启之间密钥列表中选中的密钥。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGeneral.cpp" line="106"/>
        <source>Use Binary Mode for File Operations</source>
        <translation>使用二进制模式进行文件操作</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGeneral.cpp" line="111"/>
        <source>Language</source>
        <translation>语言</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGeneral.cpp" line="118"/>
        <source>NOTE</source>
        <translation>提示</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGeneral.cpp" line="118"/>
        <source>: </source>
        <translation>：</translation>
    </message>
    <message>
        <source>GpgFrontend will restart automatically if you change the language!</source>
        <translation type="vanished">如果您更改语言，GpgFrontend 将自动重启！</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGeneral.cpp" line="123"/>
        <source>Data</source>
        <translation>数据</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGeneral.cpp" line="125"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsGeneral.cpp" line="157"/>
        <source>Clear All Data Objects (Total Size: %1)</source>
        <translation>清除所有数据对象（总大小：%1）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGeneral.cpp" line="141"/>
        <source>Reveal in File Explorer</source>
        <translation>在文件资源管理器中显示</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGeneral.cpp" line="149"/>
        <source>Confirm</source>
        <translation>确认</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGeneral.cpp" line="150"/>
        <source>Are you sure you want to clear all data objects?
This will result in the loss of all cached form positions, statuses, key servers, etc.</source>
        <translation>您确定要清除所有数据对象吗？这将导致所有缓存的窗体位置、状态、密钥服务器等丢失。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::GeneralWizard</name>
    <message>
        <location filename="../../../../src/ui/dialog/GeneralWizard.cpp" line="77"/>
        <source>Back</source>
        <translation>返回</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/GeneralWizard.cpp" line="78"/>
        <source>Continue</source>
        <translation>继续</translation>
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
        <translation>名称</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/GenerateCardKeyDialog.cpp" line="61"/>
        <source>Email</source>
        <translation>电子邮件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/GenerateCardKeyDialog.cpp" line="62"/>
        <source>Comment</source>
        <translation>注释</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/GenerateCardKeyDialog.cpp" line="63"/>
        <source>Expire Date</source>
        <translation>到期日期</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/GenerateCardKeyDialog.cpp" line="64"/>
        <source>Non Expire</source>
        <translation>永不过期</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/GenerateCardKeyDialog.cpp" line="66"/>
        <source>Warning: This Operation will overwrite keys which exist on card!</source>
        <translation>警告: 此操作会覆盖卡片上已存在的密钥!</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/GenerateCardKeyDialog.cpp" line="67"/>
        <source>Generate</source>
        <translation>生成</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/GenerateCardKeyDialog.cpp" line="84"/>
        <source>Card Key Generation</source>
        <translation>生成智能卡密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/GenerateCardKeyDialog.cpp" line="103"/>
        <source>Name must not be empty.</source>
        <translation>名称不能为空。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/GenerateCardKeyDialog.cpp" line="109"/>
        <source>Name and comment must not contain the characters &apos;(&apos;, &apos;)&apos;, &apos;&lt;&apos;, &apos;&gt;&apos; or control characters.</source>
        <translation>名称和注释不得包含字符 &apos;(&apos;, &apos;)&apos;, &apos;&lt;&apos;, &apos;&gt;&apos; 或控制字符。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/GenerateCardKeyDialog.cpp" line="115"/>
        <source>Please give a valid email address.</source>
        <translation>请提供一个有效的电子邮件地址。</translation>
    </message>
    <message>
        <source>Name must contain at least five characters.</source>
        <translation type="vanished">名称必须至少包含五个字符。</translation>
    </message>
    <message>
        <source>Please give a email address.</source>
        <translation type="vanished">请提供一个电子邮件地址。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/GenerateCardKeyDialog.cpp" line="158"/>
        <source>Success</source>
        <translation>成功</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/GenerateCardKeyDialog.cpp" line="159"/>
        <source>Card key generation completed successfully.</source>
        <translation>智能卡密钥生成成功。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/GenerateCardKeyDialog.cpp" line="165"/>
        <source>Generating</source>
        <translation>生成中</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::GenerateRevocationCert</name>
    <message>
        <location filename="../../../../src/ui/function/GenerateRevocationCert.cpp" line="44"/>
        <source>0 -&gt; No Reason.</source>
        <translation>0 -&gt; 无原因。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GenerateRevocationCert.cpp" line="44"/>
        <source>1 -&gt; This key is no more safe.</source>
        <translation>1 -&gt; 此密钥不再安全。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GenerateRevocationCert.cpp" line="45"/>
        <source>2 -&gt; Key is outdated.</source>
        <translation>2 -&gt; 密钥已过期。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GenerateRevocationCert.cpp" line="45"/>
        <source>3 -&gt; Key is no longer used</source>
        <translation>3 -&gt; 密钥不再使用</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GenerateRevocationCert.cpp" line="53"/>
        <source>Revocation Certificates</source>
        <translation>吊销证书</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GenerateRevocationCert.cpp" line="65"/>
        <source>Generate revocation certificate</source>
        <translation>生成吊销证书</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GenerateRevocationCert.cpp" line="94"/>
        <source>The revocation certificate could not be generated.</source>
        <translation>无法生成吊销证书。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::GnuPGTab</name>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="51"/>
        <source>General</source>
        <translation>通用</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="52"/>
        <source>Advanced</source>
        <translation>高级</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="54"/>
        <source>Enable GpgME Debug Log</source>
        <translation>启用 GpgME 调试日志</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="56"/>
        <source>Enable verbose GpgME logs for troubleshooting. This may include technical details about GnuPG operations.</source>
        <translation>启用详细的 GpgME 日志以进行故障排除。这可能包括关于 GnuPG 操作的技术细节。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="59"/>
        <source>Use Custom GnuPG</source>
        <translation>使用自定义 GnuPG</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="60"/>
        <source>Select GnuPG Path</source>
        <translation>选择 GnuPG 路径</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="62"/>
        <source>Terminate GnuPG background processes on exit</source>
        <translation>在退出时终止 GnuPG 后台进程</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="64"/>
        <source>This may affect other applications that are using GnuPG.</source>
        <translation>这可能会影响其他正在使用 GnuPG 的应用程序。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="66"/>
        <source>Forbid all GnuPG network connection.</source>
        <translation>禁止所有 GnuPG 网络连接。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="71"/>
        <source>Clear password cache on exit</source>
        <translation>在退出时清除密码缓存</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="73"/>
        <source>Ask gpg-agent to forget all cached passphrases when GpgFrontend closes.</source>
        <translation>在 GpgFrontend 关闭时，要求 gpg-agent 忘记所有缓存的口令。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="79"/>
        <source>Select the directory that contains the &quot;gpgconf&quot; executable.</source>
        <translation>选择包含 &quot;gpgconf&quot; 可执行文件的目录。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="107"/>
        <source>Open Directory</source>
        <translation>打开目录</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="166"/>
        <source>Maintenance</source>
        <translation>维护</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="170"/>
        <source>These operations take effect immediately and are not undone by cancelling this dialog. Restarting components briefly interrupts any in-flight GnuPG operation.</source>
        <translation>这些操作会立即生效，取消此对话框不会撤销。重新启动组件会短暂中断任何正在进行的 GnuPG 操作。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="177"/>
        <source>Clear Password Cache</source>
        <translation>清除密码缓存</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="178"/>
        <source>Clear Password Cache of GnuPG</source>
        <translation>清除 GnuPG 的密码缓存</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="182"/>
        <source>Clear password cache successfully</source>
        <translation>清除密码缓存成功</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="183"/>
        <source>Failed to clear password cache of GnuPG</source>
        <translation>无法清除 GnuPG 的密码缓存</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="187"/>
        <source>Reload Components</source>
        <translation>重新加载组件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="188"/>
        <source>Reload All GnuPG&apos;s Components</source>
        <translation>重新加载所有 GnuPG 的组件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="192"/>
        <source>Reload all the GnuPG&apos;s components successfully</source>
        <translation>成功重新加载所有 GnuPG 组件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="193"/>
        <source>Failed to reload all or one of the GnuPG&apos;s component(s)</source>
        <translation>未能重新加载所有或其中一个 GnuPG 组件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="197"/>
        <source>Restart Components</source>
        <translation>重新启动组件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="198"/>
        <source>Restart All GnuPG&apos;s Components</source>
        <translation>重新启动所有 GnuPG 的组件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="202"/>
        <source>Confirm</source>
        <translation>确认</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="203"/>
        <source>Are you sure you want to restart all of GnuPG&apos;s components?
Any GnuPG operation still running will be interrupted.</source>
        <translation>确定要重新启动 GnuPG 的所有组件吗？
任何仍在运行的 GnuPG 操作都将被中断。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="210"/>
        <source>Restart all the GnuPG&apos;s components successfully</source>
        <translation>成功重启所有 GnuPG 组件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="211"/>
        <source>Failed to restart all or one of the GnuPG&apos;s component(s)</source>
        <translation>无法重新启动所有或其中一个 GnuPG 组件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="235"/>
        <source>GnuPG Unavailable</source>
        <translation>GnuPG 不可用</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="239"/>
        <source>GnuPG cannot start: this key database&apos;s folder path is too long for GnuPG&apos;s agent socket. Choose a key database in a shorter path under Settings, Key Databases.</source>
        <translation>GnuPG 无法启动：此密钥数据库的文件夹路径对于 GnuPG 的代理套接字来说过长。请在“设置”&gt;“密钥数据库”中选择一个路径较短的密钥数据库。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="284"/>
        <source>Successful Operation</source>
        <translation>操作成功</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="286"/>
        <source>Failed Operation</source>
        <translation>操作失败</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="383"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="390"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="404"/>
        <source>Illegal GnuPG Path</source>
        <translation>非法 GnuPG 路径</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="384"/>
        <source>Target GnuPG Path is not an exists readable directory.</source>
        <translation>目标 GnuPG 路径不是现有的可读目录。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="391"/>
        <source>Target GnuPG Path is not an absolute path.</source>
        <translation>目标 GnuPG 路径不是绝对路径。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="405"/>
        <source>Target GnuPG Path contains no &quot;gpgconf&quot; executable.</source>
        <translation>目标 GnuPG 路径不包含“gpgconf”可执行文件。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="288"/>
        <source>Nothing To Do</source>
        <translation>无需操作</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsGnuPG.cpp" line="289"/>
        <source>No open key database uses GnuPG, so there was nothing to do.</source>
        <translation>没有已打开的密钥数据库使用 GnuPG，因此无需执行任何操作。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::GpgFrontendApplication</name>
    <message>
        <location filename="../../../../src/ui/GpgFrontendApplication.cpp" line="80"/>
        <source>Standard Exception Thrown</source>
        <translation>标准异常已抛出</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/GpgFrontendApplication.cpp" line="81"/>
        <source>Oops, an standard exception was thrown during the running of the program. This is not a serious problem, it may be the negligence of the programmer, please report this problem if you can.</source>
        <translation>糟糕，程序运行期间抛出了一个标准异常。这不是一个严重的问题，可能是程序员的疏忽，如果可以的话，请报告这个问题。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/GpgFrontendApplication.cpp" line="89"/>
        <source>Unhandled Exception Thrown</source>
        <translation>未处理的异常</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/GpgFrontendApplication.cpp" line="90"/>
        <source>Oops, an unhandled exception was thrown during the running of the program. This is not a serious problem, it may be the negligence of the programmer, please report this problem if you can.</source>
        <translation>糟糕，在程序运行期间引发了未处理的异常。这不是一个严重的问题，可能是程序员的疏忽，如果可以的话，请报告这个问题。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::GpgOperaHelper</name>
    <message>
        <location filename="../../../../src/ui/function/GpgOperaHelper.cpp" line="220"/>
        <source>Operation Not Supported</source>
        <translation>操作不受支持</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GpgOperaHelper.cpp" line="224"/>
        <source>Operation Cancelled</source>
        <translation>操作已取消</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GpgOperaHelper.cpp" line="228"/>
        <source>Critical Error</source>
        <translation>严重错误</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GpgOperaHelper.cpp" line="198"/>
        <source>The operation stopped before the engine returned a result.</source>
        <translation>操作在引擎返回结果之前已停止。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GpgOperaHelper.cpp" line="211"/>
        <source>The engine returned no usable result.</source>
        <translation>引擎没有返回可用的结果。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GpgOperaHelper.cpp" line="836"/>
        <source>Another operation is still running. Please wait for it to finish.</source>
        <translation>另一个操作仍在运行，请等待其完成。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::HtmlViewService</name>
    <message>
        <location filename="../../../../src/ui/html/HtmlViewService.cpp" line="93"/>
        <source>Link Not Opened</source>
        <translation>链接未打开</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/html/HtmlViewService.cpp" line="94"/>
        <source>This kind of link cannot be opened from a message:

%1</source>
        <translation>无法从消息中打开此类链接：

%1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/html/HtmlViewService.cpp" line="100"/>
        <source>Open Link?</source>
        <translation>打开链接？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/html/HtmlViewService.cpp" line="101"/>
        <source>The message links to this address:

%1

Open it in your browser?</source>
        <translation>该消息链接到以下地址：

%1

是否在浏览器中打开？</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::ImportKeyPackageDialog</name>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ImportKeyPackageDialog.cpp" line="94"/>
        <source>Import keys</source>
        <translation>导入密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ImportKeyPackageDialog.cpp" line="104"/>
        <source>Import Key Package</source>
        <translation>导入密钥包</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ImportKeyPackageDialog.cpp" line="140"/>
        <source>Choose the key package and the key file that came with it. A key file saved beside the package is found by itself.</source>
        <translation>选择密钥包及其附带的密钥文件。保存在密钥包旁边的密钥文件会被自动找到。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ImportKeyPackageDialog.cpp" line="157"/>
        <source>No file chosen yet</source>
        <translation>尚未选择文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ImportKeyPackageDialog.cpp" line="159"/>
        <source>Browse...</source>
        <translation>浏览...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ImportKeyPackageDialog.cpp" line="166"/>
        <source>Key package</source>
        <translation>密钥包</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ImportKeyPackageDialog.cpp" line="166"/>
        <source>Choose the key package</source>
        <translation>选择密钥包</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ImportKeyPackageDialog.cpp" line="168"/>
        <source>Key file</source>
        <translation>密钥文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ImportKeyPackageDialog.cpp" line="168"/>
        <source>Choose the key file</source>
        <translation>选择密钥文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ImportKeyPackageDialog.cpp" line="175"/>
        <source>Use the one beside the package</source>
        <translation>使用密钥包旁边的文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ImportKeyPackageDialog.cpp" line="201"/>
        <source>Enter the PIN that protects the key file. It was chosen when the package was exported. Nothing is imported yet.</source>
        <translation>输入保护密钥文件的 PIN。该 PIN 在导出密钥包时设置。目前尚未导入任何内容。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ImportKeyPackageDialog.cpp" line="215"/>
        <source>PIN that protects the key file</source>
        <translation>保护密钥文件的 PIN</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ImportKeyPackageDialog.cpp" line="245"/>
        <source>These keys are in the package. Untick any you do not want to import.</source>
        <translation>这些密钥位于密钥包中。取消勾选任何不想导入的密钥。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ImportKeyPackageDialog.cpp" line="252"/>
        <source>Select all</source>
        <translation>全选</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ImportKeyPackageDialog.cpp" line="253"/>
        <source>Select none</source>
        <translation>全不选</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ImportKeyPackageDialog.cpp" line="288"/>
        <source>Keys in the package</source>
        <translation>密钥包中的密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ImportKeyPackageDialog.cpp" line="379"/>
        <source>Choose Key Package</source>
        <translation>选择密钥包</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ImportKeyPackageDialog.cpp" line="380"/>
        <source>Key Package</source>
        <translation>密钥包</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ImportKeyPackageDialog.cpp" line="380"/>
        <location filename="../../../../src/ui/dialog/import_export/ImportKeyPackageDialog.cpp" line="403"/>
        <source>All Files</source>
        <translation>所有文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ImportKeyPackageDialog.cpp" line="402"/>
        <source>Choose Key File</source>
        <translation>选择密钥文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ImportKeyPackageDialog.cpp" line="403"/>
        <source>Key File</source>
        <translation>密钥文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ImportKeyPackageDialog.cpp" line="439"/>
        <source>Chosen by you.</source>
        <translation>由您选择。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ImportKeyPackageDialog.cpp" line="441"/>
        <source>Found beside the package.</source>
        <translation>在密钥包旁找到。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ImportKeyPackageDialog.cpp" line="443"/>
        <source>No key file was found beside the package.</source>
        <translation>未在密钥包旁找到密钥文件。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ImportKeyPackageDialog.cpp" line="523"/>
        <source>Opening</source>
        <translation>正在打开</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ImportKeyPackageDialog.cpp" line="610"/>
        <source>Importing</source>
        <translation>正在导入</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/ImportKeyPackageDialog.cpp" line="666"/>
        <source>Import Failed</source>
        <translation>导入失败</translation>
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
        <translation>结果</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="243"/>
        <source>Applied to the current document</source>
        <translation>已写入当前文档</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="246"/>
        <source>Not applied to the document</source>
        <translation>未写入文档</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="250"/>
        <source>Written</source>
        <translation>已写入</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="252"/>
        <source>Written to %1</source>
        <translation>已写入 %1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="256"/>
        <source>Not written: saving failed</source>
        <translation>未写入：保存失败</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="259"/>
        <source>Not written: saving stopped before this file</source>
        <translation>未写入：保存在此文件之前已停止</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="263"/>
        <source>Not saved: the staged output was removed</source>
        <translation>未保存：暂存输出已删除</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="267"/>
        <source>Not saved: the staged output could not be removed</source>
        <translation>未保存：无法删除暂存输出</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="271"/>
        <source>Withheld: a failed result&apos;s output is not used</source>
        <translation>已扣留：失败结果的输出不会被使用</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="275"/>
        <source>Not produced</source>
        <translation>未产生</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="287"/>
        <source>apply to document</source>
        <translation>写入文档</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="290"/>
        <source>remove staged output</source>
        <translation>删除暂存输出</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="294"/>
        <source>save file</source>
        <translation>保存文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="304"/>
        <source>%1 call</source>
        <translation>%1 调用</translation>
    </message>
    <message>
        <source> (code %1)</source>
        <translation type="vanished">（代码 %1）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="330"/>
        <source>The signer&apos;s public key is not in this key database, so the signature could not be checked.</source>
        <translation>签名者的公钥不在此密钥数据库中，因此无法检查该签名。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="335"/>
        <source>The signature does not match the data.</source>
        <translation>签名与数据不匹配。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="339"/>
        <source>The signature is valid, but the signer&apos;s key is not fully trusted.</source>
        <translation>签名有效，但签名者的密钥未被完全信任。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="344"/>
        <source>The signature is valid, but the signer&apos;s key has issues.</source>
        <translation>签名有效，但签名者的密钥存在问题。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="348"/>
        <source>The signing key has been revoked.</source>
        <translation>签名密钥已被吊销。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="351"/>
        <source>The signature has expired.</source>
        <translation>签名已过期。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="354"/>
        <source>The signing key has expired.</source>
        <translation>签名密钥已过期。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="357"/>
        <source>The signing key is not authorized to make signatures.</source>
        <translation>签名密钥无权进行签名。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="361"/>
        <source>The signature could not be verified because of an error.</source>
        <translation>由于发生错误，无法验证签名。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="368"/>
        <source>The signature has an unrecognized status.</source>
        <translation>签名的状态无法识别。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="406"/>
        <source>The operation was cancelled.</source>
        <translation>操作已取消。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="412"/>
        <source>The active engine does not support this operation.</source>
        <translation>当前引擎不支持此操作。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="416"/>
        <source>The active engine (%1) does not support this operation.</source>
        <translation>当前引擎（%1）不支持此操作。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="423"/>
        <source>No result was received for this item before the report was issued.</source>
        <translation>在生成报告之前未收到此项目的结果。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="429"/>
        <source>The engine finished, but the output was not saved because another item in the batch did not succeed.</source>
        <translation>引擎已完成，但由于批处理中的其他项目未成功，输出未被保存。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="438"/>
        <source>The engine finished, but the output could not be applied to the document.</source>
        <translation>引擎已完成，但无法将输出写入文档。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="443"/>
        <source>The output was not saved, and its staged copy could not be removed.</source>
        <translation>输出未被保存，且无法删除其暂存副本。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="448"/>
        <source>The engine finished, but the output could not be saved.</source>
        <translation>引擎已完成，但无法保存输出。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="453"/>
        <source>The engine reported an error.</source>
        <translation>引擎报告了一个错误。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="457"/>
        <source>The engine returned no usable result.</source>
        <translation>引擎没有返回可用的结果。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="462"/>
        <source>The operation failed without a reported reason.</source>
        <translation>操作失败，但没有报告原因。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="469"/>
        <source>The engine reported an error, but the output was kept.</source>
        <translation>引擎报告了一个错误，但输出已保留。</translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="497"/>
        <source>%n key(s) could not be used.</source>
        <translation>
            <numerusform>有 %n 个密钥无法使用。</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="510"/>
        <source>Review the items below.</source>
        <translation>请查看下方各项。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="524"/>
        <source>Run the operation again when ready.</source>
        <translation>准备好后请重新执行该操作。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="527"/>
        <source>Use a key database with an engine that supports this operation.</source>
        <translation>请使用其引擎支持此操作的密钥数据库。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="539"/>
        <source>Check that the destination is writable and has free space, then run the operation again.</source>
        <translation>请检查目标位置是否可写且有足够空间，然后重新执行该操作。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="552"/>
        <source>Import the signer&apos;s public key and verify again.</source>
        <translation>请导入签名者的公钥后重新验证。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="564"/>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="1765"/>
        <source>Outcome</source>
        <translation>结果概要</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="592"/>
        <source>Engine result</source>
        <translation>引擎结果</translation>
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
        <translation>输出</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="1212"/>
        <source>Output error</source>
        <translation>输出错误</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="1760"/>
        <source>Operation</source>
        <translation>操作</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="1770"/>
        <source>Items</source>
        <translation>条目</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="1776"/>
        <source>Engine</source>
        <translation>引擎</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="1785"/>
        <source>Reference</source>
        <translation>参考</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="1791"/>
        <source>Issued</source>
        <translation>签发时间</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="1798"/>
        <source>Report hash</source>
        <translation>报告哈希</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="1829"/>
        <source>Engine report</source>
        <translation>引擎报告</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="604"/>
        <source>Message</source>
        <translation>消息</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="312"/>
        <source>code %1</source>
        <translation>代码 %1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="620"/>
        <source>Suggestion</source>
        <translation>建议</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="626"/>
        <source>Input SHA-256</source>
        <translation>输入 SHA-256</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="663"/>
        <source>Details</source>
        <translation>详情</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="697"/>
        <source>Some staged output could not be removed; its location is listed below.</source>
        <translation>部分暂存输出无法删除，其位置列在下方。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="721"/>
        <source>All output files were written.</source>
        <translation>所有输出文件均已写入。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="724"/>
        <source>No output files were written.</source>
        <translation>没有写入任何输出文件。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="733"/>
        <source>The current document was not changed.</source>
        <translation>当前文档未被更改。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="777"/>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="809"/>
        <source>%1 of %2 items completed.</source>
        <translation>%2 个项目中已完成 %1 个。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="847"/>
        <source>Current document</source>
        <translation>当前文档</translation>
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
        <translation>已完成，但有警告</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="976"/>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="1015"/>
        <source>Failed</source>
        <translation>失败</translation>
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
        <translation>不支持</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="985"/>
        <source>Not reported</source>
        <translation>未报告</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="989"/>
        <source>Not saved</source>
        <translation>未保存</translation>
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
        <translation>部分失败</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="1031"/>
        <source>%1 completed (%2 with warnings)</source>
        <translation>%1 个已完成（%2 个有警告）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="1036"/>
        <source>%1 completed</source>
        <translation>%1 个已完成</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="1041"/>
        <source>%1 not saved</source>
        <translation>%1 个未保存</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="1046"/>
        <source>%1 failed</source>
        <translation>%1 个失败</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="1051"/>
        <source>%1 cancelled</source>
        <translation>%1 个已取消</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="1056"/>
        <source>%1 not supported</source>
        <translation>%1 个不支持</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="1061"/>
        <source>%1 not reported</source>
        <translation>%1 个未报告</translation>
    </message>
    <message>
        <source>Engine error (%1)</source>
        <translation type="vanished">引擎错误（%1）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="1183"/>
        <source>Engine error</source>
        <translation>引擎错误</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="1188"/>
        <source>Application error</source>
        <translation>应用程序错误</translation>
    </message>
    <message>
        <source>Engine detail (%1)</source>
        <translation type="vanished">引擎详情（%1）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="1195"/>
        <source>Engine detail</source>
        <translation>引擎详情</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="1205"/>
        <source>System: %1</source>
        <translation>系统：%1</translation>
    </message>
    <message>
        <source>Output error (%1)</source>
        <translation type="vanished">输出错误（%1）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="1307"/>
        <source>The operation failed. The message below is all that was reported.</source>
        <translation>操作失败。下方的消息是报告的全部内容。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="1311"/>
        <source>The operation completed with warnings. The message below is all that was reported.</source>
        <translation>操作已完成，但有警告。下方的消息是报告的全部内容。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::InfoBoardWidget</name>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidget.cpp" line="75"/>
        <source>Copy</source>
        <translation>复制</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidget.cpp" line="76"/>
        <source>Save</source>
        <translation>保存</translation>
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
        <translation>复制状态文本</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidget.cpp" line="81"/>
        <source>Save status text to file</source>
        <translation>将状态文本保存到文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidget.cpp" line="82"/>
        <source>Magnify the generated document</source>
        <translation>放大生成的文档</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidget.cpp" line="83"/>
        <source>Clear status panel</source>
        <translation>清除状态面板</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidget.cpp" line="130"/>
        <location filename="../../../../src/ui/widgets/InfoBoardWidget.cpp" line="565"/>
        <source>Operation status will appear here.</source>
        <translation>操作状态将显示在此处。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidget.cpp" line="197"/>
        <source>Status</source>
        <translation>状态</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidget.cpp" line="198"/>
        <source>Details</source>
        <translation>详细信息</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidget.cpp" line="199"/>
        <source>Show the summary report</source>
        <translation>显示摘要报告</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidget.cpp" line="200"/>
        <source>Show the raw status text</source>
        <translation>显示原始状态文本</translation>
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
        <translation>安全操作报告</translation>
    </message>
    <message>
        <source>Completed with warnings — please review the details.</source>
        <translation type="vanished">完成时存在警告 — 请查看详细信息。</translation>
    </message>
    <message>
        <source>%1 completed with warnings — please review the details.</source>
        <translation type="vanished">%1 完成时存在警告 — 请查看详细信息。</translation>
    </message>
    <message>
        <source>The operation failed. See the details for more information.</source>
        <translation type="vanished">操作失败。请查看详细信息以获取更多信息。</translation>
    </message>
    <message>
        <source>%1 failed. See the details for more information.</source>
        <translation type="vanished">%1 失败。请查看详细信息以获取更多信息。</translation>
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
        <translation>错误</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="1022"/>
        <location filename="../../../../src/ui/widgets/InfoBoardWidget.cpp" line="313"/>
        <source>Information</source>
        <translation>信息</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidget.cpp" line="322"/>
        <source>The operation finished and everything checked out.</source>
        <translation>操作已完成，所有检查通过。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidget.cpp" line="324"/>
        <source>The operation finished, but something needs your attention. Read the details below.</source>
        <translation>操作已完成，但有些事项需要您注意。请阅读下面的详细信息。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidget.cpp" line="328"/>
        <source>The operation failed, or the result cannot be trusted. Read the details below.</source>
        <translation>操作失败，或结果不可信。请阅读下面的详细信息。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidget.cpp" line="333"/>
        <source>Nothing has been checked yet. The light turns green, orange or red once an operation finishes.</source>
        <translation>尚未进行任何检查。操作完成后，指示灯将变为绿色、橙色或红色。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidget.cpp" line="351"/>
        <source>Green</source>
        <translation>绿色</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidget.cpp" line="351"/>
        <source>Everything went well</source>
        <translation>一切顺利</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidget.cpp" line="352"/>
        <source>Orange</source>
        <translation>橙色</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidget.cpp" line="353"/>
        <source>Done, but check the details</source>
        <translation>已完成，但请检查详细信息</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidget.cpp" line="354"/>
        <source>Red</source>
        <translation>红色</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidget.cpp" line="355"/>
        <source>Failed, or the result cannot be trusted</source>
        <translation>失败，或结果不可信</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidget.cpp" line="356"/>
        <source>Grey</source>
        <translation>灰色</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidget.cpp" line="357"/>
        <source>Idle, nothing checked yet</source>
        <translation>空闲，尚未检查任何内容</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidget.cpp" line="390"/>
        <source>[%1] No details available.</source>
        <translation>[%1] 无详细信息。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidgetDocument.cpp" line="248"/>
        <source>DETAILS</source>
        <translation>详情</translation>
    </message>
    <message>
        <source>GPGFRONTEND SECURITY REPORT</source>
        <translation type="vanished">GPGFRONTEND 安全报告</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidgetDocument.cpp" line="194"/>
        <source>No operation yet.
Results will appear here as a summary document.</source>
        <translation>暂无操作。
结果将作为摘要文档显示在此处。</translation>
    </message>
    <message>
        <source>OPERATION</source>
        <translation type="vanished">操作</translation>
    </message>
    <message>
        <source>STATUS</source>
        <translation type="vanished">状态</translation>
    </message>
    <message>
        <source>ENGINE</source>
        <translation type="vanished">引擎</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidgetExport.cpp" line="44"/>
        <source>Copied</source>
        <translation>已复制</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidgetExport.cpp" line="120"/>
        <location filename="../../../../src/ui/widgets/InfoBoardWidgetExport.cpp" line="153"/>
        <source>Unable to Save</source>
        <translation>无法保存</translation>
    </message>
    <message>
        <source>The content could not be captured.</source>
        <translation type="vanished">无法捕获内容。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidgetExport.cpp" line="92"/>
        <source>GpgFrontend Security Report</source>
        <translation>GpgFrontend 安全报告</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidgetExport.cpp" line="93"/>
        <source>Cryptographic operation result report</source>
        <translation>加密操作结果报告</translation>
    </message>
    <message>
        <source>Hash: </source>
        <translation type="vanished">哈希：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidgetExport.cpp" line="121"/>
        <source>The image could not be saved.</source>
        <translation>无法保存图像。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidgetExport.cpp" line="132"/>
        <source>Export Certificate</source>
        <translation>导出证书</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidgetExport.cpp" line="133"/>
        <source>PNG Image (*.png);;All Files (*)</source>
        <translation>PNG 图像 (*.png);;所有文件 (*)</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidgetExport.cpp" line="146"/>
        <source>Save Status Panel Content</source>
        <translation>保存状态面板内容</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidgetExport.cpp" line="147"/>
        <source>Text Files (*.txt);;All Files (*)</source>
        <translation>文本文件 (*.txt);;所有文件 (*)</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidgetExport.cpp" line="154"/>
        <source>The file could not be saved. Please check the path and permissions.</source>
        <translation>无法保存文件。请检查路径和权限。</translation>
    </message>
    <message>
        <source>File Hash Information</source>
        <translation type="vanished">文件哈希信息</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidgetResults.cpp" line="208"/>
        <source>Issued:  %1</source>
        <translation>签发日期：  %1</translation>
    </message>
    <message>
        <source>Hash: %1</source>
        <translation type="vanished">哈希： %1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidgetResults.cpp" line="162"/>
        <source>Report status: %1. This seal is GpgFrontend&apos;s report branding; it is not a signature.</source>
        <translation>报告状态：%1。此印章是 GpgFrontend 的报告标识；它不是签名。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidgetResults.cpp" line="216"/>
        <source>Report hash: %1</source>
        <translation>报告哈希：%1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidgetResults.cpp" line="225"/>
        <source>Export certificate as PNG image</source>
        <translation>将证书导出为 PNG 图像</translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/widgets/InfoBoardWidgetResults.cpp" line="277"/>
        <source>… %n more card(s) for this item (%1)</source>
        <translation>
            <numerusform>… 此项目还有 %n 张卡片（%1）</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidgetResults.cpp" line="279"/>
        <source>Show</source>
        <translation>显示</translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/widgets/InfoBoardWidgetResults.cpp" line="293"/>
        <source>… %n more item(s): %1</source>
        <translation>
            <numerusform>… 还有 %n 个项目：%1</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidgetResults.cpp" line="295"/>
        <source>Show all</source>
        <translation>全部显示</translation>
    </message>
    <message>
        <source>Operation: %1</source>
        <translation type="vanished">操作： %1</translation>
    </message>
    <message>
        <source>Status:    %1</source>
        <translation type="vanished">状态：    %1</translation>
    </message>
    <message>
        <source>SHA-256:   %1</source>
        <translation type="vanished">SHA-256:   %1</translation>
    </message>
    <message>
        <source>Decrypt</source>
        <translation type="vanished">解密</translation>
    </message>
    <message>
        <source>RECIPIENT</source>
        <translation type="vanished">接收者</translation>
    </message>
    <message>
        <source>Sign</source>
        <translation type="vanished">签名</translation>
    </message>
    <message>
        <source>Verify</source>
        <translation type="vanished">验证</translation>
    </message>
    <message>
        <source>SIGNER</source>
        <translation type="vanished">签署人</translation>
    </message>
    <message>
        <source>Engine:    %1</source>
        <translation type="vanished">引擎:    %1</translation>
    </message>
    <message>
        <source>Details:   %1</source>
        <translation type="vanished">详情:   %1</translation>
    </message>
    <message>
        <source>OK</source>
        <translation type="vanished">确定</translation>
    </message>
    <message>
        <source>Failed</source>
        <translation type="vanished">失败</translation>
    </message>
    <message>
        <source>… and %1 more</source>
        <translation type="vanished">… 还有 %1 项</translation>
    </message>
    <message>
        <source>  SHA-256: %1</source>
        <translation type="vanished">SHA-256: %1</translation>
    </message>
    <message>
        <source>  Signer: %1</source>
        <translation type="vanished">签署人: %1</translation>
    </message>
    <message>
        <source>  Key ID: %1</source>
        <translation type="vanished">密钥 ID: %1</translation>
    </message>
    <message>
        <source>  Signed: %1</source>
        <translation type="vanished">签名: %1</translation>
    </message>
    <message>
        <source>  Invalid signer: %1 — %2</source>
        <translation type="vanished">无效签署人: %1 — %2</translation>
    </message>
    <message>
        <source>Encrypt</source>
        <translation type="vanished">加密</translation>
    </message>
    <message>
        <source>  Recipient: %1</source>
        <translation type="vanished">接收者: %1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidgetExport.cpp" line="142"/>
        <source>Replace File</source>
        <translation>替换文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/InfoBoardWidgetExport.cpp" line="143"/>
        <source>&quot;%1&quot; already exists. Replace it?</source>
        <translation>“%1” 已存在。是否替换？</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::InfoTab</name>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="280"/>
        <source>Developer</source>
        <translation>开发者</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="258"/>
        <source>A user-friendly OpenPGP tool for encryption, signing, and key management.</source>
        <translation>一个用户友好的 OpenPGP 工具，用于加密、签名和密钥管理。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="276"/>
        <source>Developed and maintained by Saturneric.</source>
        <translation>由 Saturneric 开发和维护。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="277"/>
        <source>Report an issue on GitHub</source>
        <translation>在 GitHub 上报告问题</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="277"/>
        <source>About and contact information</source>
        <translation>关于与联系信息</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="286"/>
        <source>Website:</source>
        <translation>网站：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="289"/>
        <source>Documentation:</source>
        <translation>文档：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="290"/>
        <source>User guides and overview</source>
        <translation>用户指南与概述</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="292"/>
        <source>Source code:</source>
        <translation>源代码：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="295"/>
        <source>Release notes:</source>
        <translation>发行说明：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="296"/>
        <source>Changelog and downloads</source>
        <translation>更新日志与下载</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="300"/>
        <source>Resources</source>
        <translation>资源</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="307"/>
        <source>GpgFrontend is free software, licensed under &lt;a href=&quot;https://www.gnu.org/licenses/gpl-3.0.html&quot;&gt;GPL-3.0-or-later&lt;/a&gt;.</source>
        <translation>GpgFrontend 是自由软件，采用 &lt;a href=&quot;https://www.gnu.org/licenses/gpl-3.0.html&quot;&gt;GPL-3.0-or-later&lt;/a&gt; 许可证授权。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::InstantMessagingTab</name>
    <message>
        <source>Message Book Phrase</source>
        <translation type="vanished">消息簿短语</translation>
    </message>
    <message>
        <source>A long secret you share with one friend. It makes your messages look like random text, so nobody can tell they are PGP at all. You and your friend must use exactly the same phrase.</source>
        <translation type="vanished">与一位朋友共享的长秘密。它让你的消息看起来像随机文本，因此没人能看出它们是PGP。你和朋友必须使用完全相同的短语。</translation>
    </message>
    <message>
        <source>No phrase set. Messages use the built-in default book.</source>
        <translation type="vanished">未设置短语。消息使用内置默认簿。</translation>
    </message>
    <message>
        <source>Generate</source>
        <translation type="vanished">生成</translation>
    </message>
    <message>
        <source>Create a new random phrase. Share it with your friend so you both use the same one.</source>
        <translation type="vanished">创建新的随机短语。与朋友分享，以便你们使用相同的短语。</translation>
    </message>
    <message>
        <source>Show</source>
        <translation type="vanished">显示</translation>
    </message>
    <message>
        <source>Show or hide the phrase.</source>
        <translation type="vanished">显示或隐藏短语。</translation>
    </message>
    <message>
        <source>Copy</source>
        <translation type="vanished">复制</translation>
    </message>
    <message>
        <source>Copy the phrase to the clipboard.</source>
        <translation type="vanished">将短语复制到剪贴板。</translation>
    </message>
    <message>
        <source>Paste</source>
        <translation type="vanished">粘贴</translation>
    </message>
    <message>
        <source>Replace the phrase with the one on the clipboard.</source>
        <translation type="vanished">用剪贴板上的短语替换当前短语。</translation>
    </message>
    <message>
        <source>Clear</source>
        <translation type="vanished">清除</translation>
    </message>
    <message>
        <source>Remove the phrase and fall back to the default book.</source>
        <translation type="vanished">移除短语并回退到默认口令本。</translation>
    </message>
    <message>
        <source>Book Fingerprint</source>
        <translation type="vanished">口令本指纹</translation>
    </message>
    <message>
        <source>A short code made from your phrase. Read it out with your friend to be sure you both have the same one. Unlike the phrase, this code is safe to say out loud.</source>
        <translation type="vanished">由您的短语生成的短代码。与您的朋友大声读出，以确保你们拥有相同的代码。与短语不同，此代码可以大声说出。</translation>
    </message>
    <message>
        <source>Copy the fingerprint to the clipboard.</source>
        <translation type="vanished">将指纹复制到剪贴板。</translation>
    </message>
    <message>
        <source>The phrase is stored in the encrypted cache, never in the settings file. Send it to your friend over a private channel.</source>
        <translation type="vanished">短语存储在加密缓存中，绝不会存储在设置文件中。请通过私密渠道发送给您的朋友。</translation>
    </message>
    <message>
        <source>Hide</source>
        <translation type="vanished">隐藏</translation>
    </message>
    <message>
        <source>No phrase set. Using the built-in default.</source>
        <translation type="vanished">未设置短语。使用内置默认值。</translation>
    </message>
    <message>
        <source>Phrase set. %1 characters.</source>
        <translation type="vanished">已设置短语。共 %1 个字符。</translation>
    </message>
    <message>
        <source>Calculating…</source>
        <translation type="vanished">正在计算…</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::IntroPage</name>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="314"/>
        <source>Welcome to GpgFrontend</source>
        <translation>欢迎使用 GpgFrontend</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="315"/>
        <source>Let&apos;s get you started in just a moment.</source>
        <translation>稍等片刻，即将为您开启。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="318"/>
        <source>A simple, privacy-focused OpenPGP tool for text, files, and keys.</source>
        <translation>一款简洁、注重隐私的 OpenPGP 工具，用于文本、文件和密钥。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="321"/>
        <source>Language:</source>
        <translation>语言：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="322"/>
        <source>System Default</source>
        <translation>系统默认</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="325"/>
        <source>&lt;b&gt;GpgFrontend&lt;/b&gt; helps you encrypt, decrypt, sign, and verify messages and files with OpenPGP. This short wizard will point you to the most useful places to start.</source>
        <translation>&lt;b&gt;GpgFrontend&lt;/b&gt; 帮助你使用 OpenPGP 加密、解密、签名和验证消息和文件。这个简短的向导将引导你到最实用的地方开始使用。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="344"/>
        <source>You can change update checking, key database, and appearance settings later from the application settings.</source>
        <translation>你可以在应用程序设置中稍后更改更新检查、密钥数据库和外观设置。</translation>
    </message>
    <message>
        <source>You can change language, update checking, key database, and appearance settings later from the application settings.</source>
        <translation type="vanished">你可以在应用程序设置中稍后更改语言、更新检查、密钥数据库和外观设置。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="330"/>
        <source>Star GpgFrontend on GitHub</source>
        <translation>在 GitHub 上为 GpgFrontend 加星</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="331"/>
        <source>GpgFrontend is free and open source. A star helps more people discover it and keeps the project moving forward.</source>
        <translation>GpgFrontend 是免费开源软件。您的加星能帮助更多人发现它，并推动项目持续发展。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="335"/>
        <source>Open the overview page</source>
        <translation>打开概览页面</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="336"/>
        <source>Get a quick tour of the main features and common workflows.</source>
        <translation>快速浏览主要功能和常见工作流程。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="339"/>
        <source>Fundamental concepts</source>
        <translation>基本概念</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="340"/>
        <source>Understand public keys, private keys, encryption, signing, and trust.</source>
        <translation>理解公钥、私钥、加密、签名和信任。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="317"/>
        <source>Pick your language. Then see where to start.</source>
        <translation>选择您的语言，然后了解从哪里开始。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="327"/>
        <source>&lt;b&gt;GpgFrontend&lt;/b&gt; encrypts, decrypts, signs and checks text and files with OpenPGP. This window shows you where to start.</source>
        <translation>&lt;b&gt;GpgFrontend&lt;/b&gt; 使用 OpenPGP 加密、解密、签名和验证文本与文件。此窗口将向您展示从哪里开始。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="336"/>
        <source>Fundamental Concepts</source>
        <translation>基本概念</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="337"/>
        <source>New to OpenPGP? Read this first. It explains what a key is and how encryption works, in plain words.</source>
        <translation>初次接触 OpenPGP？请先阅读本文。它用通俗的语言解释了什么是密钥以及加密如何工作。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="340"/>
        <source>The Main Window</source>
        <translation>主窗口</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="341"/>
        <source>Learn where things are in the main window.</source>
        <translation>了解主窗口中各功能的位置。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="344"/>
        <source>Nothing in this window is permanent. You can change everything it sets later in Settings.</source>
        <translation>此窗口中的设置并非永久生效。您之后可以在设置中更改它设置的所有内容。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::KeyActionState</name>
    <message>
        <location filename="../../../../src/ui/main_window/KeyActionState.cpp" line="44"/>
        <source>Select a key first.</source>
        <translation>请先选择一个密钥。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyActionState.cpp" line="49"/>
        <source>Select exactly one key for this.</source>
        <translation>请精确选择一个密钥执行此操作。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyActionState.cpp" line="54"/>
        <source>Only available for a key, not a key group.</source>
        <translation>仅适用于单个密钥，不适用于密钥组。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyActionState.cpp" line="60"/>
        <source>Only available for a key you own the private half of.</source>
        <translation>仅适用于您拥有私钥的密钥。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyActionState.cpp" line="66"/>
        <source>Check or select at least one key first.</source>
        <translation>请先勾选或选择至少一个密钥。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyActionState.cpp" line="138"/>
        <source>This key carries no email address.</source>
        <translation>此密钥未关联电子邮件地址。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyActionState.cpp" line="176"/>
        <source>You need a private key to certify with.</source>
        <translation>您需要一个私钥才能进行认证。</translation>
    </message>
    <message>
        <source>Certifying is for vouching for someone else&apos;s key.</source>
        <translation type="vanished">认证是为他人的密钥作担保。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyActionState.cpp" line="198"/>
        <source>Tick the box beside at least one key first.</source>
        <translation>请先勾选至少一个密钥旁的选框。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyActionState.cpp" line="220"/>
        <source>Expiry can only be changed on keys you own.</source>
        <translation>仅能为您拥有的密钥修改过期时间。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyActionState.cpp" line="231"/>
        <source>This keyring holds no private keys.</source>
        <translation>此密钥环中不包含任何私钥。</translation>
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
        <translation>签名</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyAlgoEditor.cpp" line="88"/>
        <source>Authenticate</source>
        <translation>认证</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyAlgoEditor.cpp" line="101"/>
        <source>Algorithm</source>
        <translation>算法</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyAlgoEditor.cpp" line="102"/>
        <source>Key length</source>
        <translation>密钥长度</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyAlgoEditor.cpp" line="103"/>
        <source>Paired with</source>
        <translation>配对</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyAlgoEditor.cpp" line="104"/>
        <source>Its key length</source>
        <translation>其密钥长度</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyAlgoEditor.cpp" line="105"/>
        <source>Usage</source>
        <translation>用法</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyAlgoEditor.cpp" line="106"/>
        <source>Expires</source>
        <translation>过期</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyAlgoEditor.cpp" line="109"/>
        <source>A hybrid algorithm combines a post-quantum algorithm with a classical one, so the key stays safe if either is broken.</source>
        <translation>混合算法将后量子算法与经典算法相结合，因此即使其中任一算法被攻破，密钥仍保持安全。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::KeyCategoryEditDialog</name>
    <message>
        <location filename="../../../../src/ui/dialog/KeyCategoryEditDialog.cpp" line="186"/>
        <source>Edit Category</source>
        <translation>编辑分类</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyCategoryEditDialog.cpp" line="186"/>
        <source>New Category</source>
        <translation>新建分类</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyCategoryEditDialog.cpp" line="191"/>
        <source>Edit Key Category</source>
        <translation>编辑密钥分类</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyCategoryEditDialog.cpp" line="191"/>
        <source>Create a Key Category</source>
        <translation>创建密钥分类</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyCategoryEditDialog.cpp" line="198"/>
        <source>Categories sort keys into your own groups in the key list. A key can belong to several categories.</source>
        <translation>分类可将密钥归入密钥列表中您自己的分组。一个密钥可以属于多个分类。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyCategoryEditDialog.cpp" line="222"/>
        <source>e.g. Work Contacts</source>
        <translation>例如：工作联系人</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyCategoryEditDialog.cpp" line="268"/>
        <source>Custom Colour</source>
        <translation>自定义颜色</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyCategoryEditDialog.cpp" line="270"/>
        <source>Custom Colour...</source>
        <translation>自定义颜色...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyCategoryEditDialog.cpp" line="285"/>
        <source>Name</source>
        <translation>名称</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyCategoryEditDialog.cpp" line="286"/>
        <source>Colour</source>
        <translation>颜色</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyCategoryEditDialog.cpp" line="294"/>
        <source>Save</source>
        <translation>保存</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyCategoryEditDialog.cpp" line="294"/>
        <source>Create</source>
        <translation>创建</translation>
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
            <numerusform>选中的 %n 个密钥将添加到此分类。</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyCategoryEditDialog.cpp" line="362"/>
        <source>Custom Colour (%1)...</source>
        <translation>自定义颜色 (%1)...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyCategoryEditDialog.cpp" line="373"/>
        <source>Choose Category Colour</source>
        <translation>选择分类颜色</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyCategoryEditDialog.cpp" line="394"/>
        <source>Category Name</source>
        <translation>分类名称</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::KeyCategoryRules</name>
    <message>
        <location filename="../../../../src/ui/dialog/KeyCategoryRules.cpp" line="82"/>
        <source>The name is too long.</source>
        <translation>名称过长。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyCategoryRules.cpp" line="86"/>
        <source>A category with this name already exists.</source>
        <translation>已存在使用此名称的分类。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyCategoryRules.cpp" line="101"/>
        <source>Red</source>
        <translation>红色</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyCategoryRules.cpp" line="102"/>
        <source>Orange</source>
        <translation>橙色</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyCategoryRules.cpp" line="104"/>
        <source>Amber</source>
        <translation>琥珀色</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyCategoryRules.cpp" line="106"/>
        <source>Yellow</source>
        <translation>黄色</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyCategoryRules.cpp" line="108"/>
        <source>Lime</source>
        <translation>青柠色</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyCategoryRules.cpp" line="110"/>
        <source>Green</source>
        <translation>绿色</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyCategoryRules.cpp" line="112"/>
        <source>Emerald</source>
        <translation>翡翠绿</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyCategoryRules.cpp" line="114"/>
        <source>Teal</source>
        <translation>蓝绿色</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyCategoryRules.cpp" line="116"/>
        <source>Cyan</source>
        <translation>青色</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyCategoryRules.cpp" line="119"/>
        <source>Sky</source>
        <translation>天蓝色</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyCategoryRules.cpp" line="120"/>
        <source>Blue</source>
        <translation>蓝色</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyCategoryRules.cpp" line="122"/>
        <source>Indigo</source>
        <translation>靛蓝色</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyCategoryRules.cpp" line="124"/>
        <source>Violet</source>
        <translation>紫罗兰色</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyCategoryRules.cpp" line="126"/>
        <source>Purple</source>
        <translation>紫色</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyCategoryRules.cpp" line="128"/>
        <source>Fuchsia</source>
        <translation>紫红色</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyCategoryRules.cpp" line="130"/>
        <source>Pink</source>
        <translation>粉色</translation>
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
        <translation>藏青色</translation>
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
        <translation type="vanished">密钥数据库名称</translation>
    </message>
    <message>
        <source>Key Database Path</source>
        <translation type="vanished">密钥数据库路径</translation>
    </message>
    <message>
        <source>Key Database Engine</source>
        <translation type="vanished">密钥数据库引擎</translation>
    </message>
    <message>
        <source>Select A Key Database Path</source>
        <translation type="vanished">选择一个密钥数据库路径</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyDatabaseEditDialog.cpp" line="140"/>
        <source>Convert to Relative Path</source>
        <translation>转换为相对路径</translation>
    </message>
    <message>
        <source>Key Database Info</source>
        <translation type="vanished">密钥数据库信息</translation>
    </message>
    <message>
        <source>Key Database Path (Automatically Generated)</source>
        <translation type="vanished">密钥数据库路径 (自动生成)</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyDatabaseEditDialog.cpp" line="136"/>
        <source>Name</source>
        <translation>名称</translation>
    </message>
    <message>
        <source>Path</source>
        <translation type="vanished">路径</translation>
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
        <translation>选择文件夹…</translation>
    </message>
    <message>
        <source>Automatic</source>
        <translation type="vanished">自动</translation>
    </message>
    <message>
        <source>Manual</source>
        <translation type="vanished">手动</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyDatabaseEditDialog.cpp" line="137"/>
        <source>Folder</source>
        <translation>文件夹</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyDatabaseEditDialog.cpp" line="141"/>
        <source>e.g. Personal Keys</source>
        <translation>例如：个人密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyDatabaseEditDialog.cpp" line="159"/>
        <source>Open Directory</source>
        <translation>打开目录</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyDatabaseEditDialog.cpp" line="171"/>
        <source>Illegal GnuPG Key Database Path</source>
        <translation>非法的 GnuPG 密钥数据库路径</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyDatabaseEditDialog.cpp" line="172"/>
        <source>Target GnuPG Key Database Path is not an exists readable directory.</source>
        <translation>目标 GnuPG 密钥数据库路径不是现有的可读目录。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyDatabaseEditDialog.cpp" line="228"/>
        <source>Add Key Database</source>
        <translation>添加密钥数据库</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyDatabaseEditDialog.cpp" line="229"/>
        <source>New key database in your profile</source>
        <translation>在配置文件中新建密钥数据库</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyDatabaseEditDialog.cpp" line="231"/>
        <source>GpgFrontend picks the folder and keeps it inside your profile, so this key database travels with it. Just choose a name.</source>
        <translation>GpgFrontend 会选择文件夹并将其保存在您的配置文件中，因此该密钥数据库会随配置文件一起迁移。只需选择一个名称即可。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyDatabaseEditDialog.cpp" line="236"/>
        <source>Rename Key Database</source>
        <translation>重命名密钥数据库</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyDatabaseEditDialog.cpp" line="237"/>
        <source>Rename this key database</source>
        <translation>重命名此密钥数据库</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyDatabaseEditDialog.cpp" line="238"/>
        <source>The folder it is kept in is named after it, and is renamed too.</source>
        <translation>它所在的文件夹以它命名，并且也会一并重命名。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyDatabaseEditDialog.cpp" line="243"/>
        <source>Add Key Database On This Computer</source>
        <translation>在本计算机上添加密钥数据库</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyDatabaseEditDialog.cpp" line="244"/>
        <source>New key database on this computer</source>
        <translation>在本计算机上新建密钥数据库</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyDatabaseEditDialog.cpp" line="246"/>
        <source>Choose a folder yourself. A key database outside your profile belongs to this computer alone, and a profile package never carries it.</source>
        <translation>自行选择文件夹。配置文件之外的密钥数据库仅属于这台计算机，配置文件包不会携带它。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyDatabaseEditDialog.cpp" line="252"/>
        <source>Edit Key Database</source>
        <translation>编辑密钥数据库</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyDatabaseEditDialog.cpp" line="253"/>
        <source>Key database on this computer</source>
        <translation>本计算机上的密钥数据库</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyDatabaseEditDialog.cpp" line="255"/>
        <source>This key database belongs to this computer alone, and a profile package never carries it.</source>
        <translation>此密钥数据库仅属于本机，配置文件包绝不会携带它。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyDatabaseEditDialog.cpp" line="305"/>
        <source>Choose a name first</source>
        <translation>请先选择名称</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyDatabaseEditDialog.cpp" line="306"/>
        <source>No folder chosen yet</source>
        <translation>尚未选择文件夹</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyDatabaseEditDialog.cpp" line="362"/>
        <source>&quot;%1&quot; is reserved for the Built-in Key Database. Turn that one on in its section of the Key Databases settings, or pick another name.</source>
        <translation>“%1”是内置密钥数据库的保留名称。请在密钥数据库设置的对应区域中启用该数据库，或选择其他名称。</translation>
    </message>
    <message>
        <source>GpgFrontend picks a safe location for you. Just choose a name.</source>
        <translation type="vanished">GpgFrontend 将为您选取一个安全位置，只需选择一个名称即可。</translation>
    </message>
    <message>
        <source>Pick an existing folder yourself. For advanced setups.</source>
        <translation type="vanished">自行选取现有文件夹，适用于高级设置。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyDatabaseEditDialog.cpp" line="353"/>
        <source>The key database name cannot be empty.</source>
        <translation>密钥数据库名称不能为空</translation>
    </message>
    <message>
        <source>&quot;%1&quot; is the name of the key database GpgFrontend derives from your OpenPGP engine. Turn that one on with the checkbox in Key Database settings, or pick another name.</source>
        <translation type="vanished">“%1”是 GpgFrontend 从您的 OpenPGP 引擎派生的密钥数据库名称。请在密钥数据库设置中通过复选框启用该名称，或选择其他名称。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyDatabaseEditDialog.cpp" line="370"/>
        <source>The key database path cannot be empty.</source>
        <translation>密钥数据库路径不能为空</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyDatabaseEditDialog.cpp" line="381"/>
        <source>A key database with the name &apos;%1&apos; already exists. Please choose a different name.</source>
        <translation>名称为&apos;%1&apos;的密钥数据库已经存在。请选择其他名称。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::KeyDatabasesTab</name>
    <message>
        <source>Name</source>
        <translation type="vanished">名称</translation>
    </message>
    <message>
        <source>Backend Type</source>
        <translation type="vanished">后端类型</translation>
    </message>
    <message>
        <source>Status</source>
        <translation type="vanished">状态</translation>
    </message>
    <message>
        <source>Path</source>
        <translation type="vanished">路径</translation>
    </message>
    <message>
        <source>Real Path</source>
        <translation type="vanished">实际路径</translation>
    </message>
    <message>
        <source>Add New Key Database</source>
        <translation type="vanished">添加新密钥数据库</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="510"/>
        <source>Unreadable Key Database Settings</source>
        <translation>无法读取的密钥数据库设置</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="511"/>
        <source>Your saved key database list exists but could not be read. This usually means it was written by another installation, or with a different application key.</source>
        <translation>您的已保存密钥数据库列表存在但无法读取。这通常意味着它是由其他安装或使用不同的应用密钥写入的。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="515"/>
        <source>Saving now replaces it with the list shown here. The previous list cannot be recovered afterwards.</source>
        <translation>现在保存将用此处显示的列表替换它。之前的列表之后无法恢复。</translation>
    </message>
    <message>
        <source>N/A</source>
        <translation type="vanished">不适用</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1075"/>
        <source>No Key Database Selected</source>
        <translation>未选择任何密钥数据库</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1076"/>
        <source>Please select a key database to edit.</source>
        <translation>请选择要编辑的密钥数据库。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1029"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1160"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1258"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1324"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1654"/>
        <source>Duplicate Key Database Paths</source>
        <translation>重复的密钥数据库路径</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="831"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1385"/>
        <source>Remove Reference</source>
        <translation>移除引用</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="833"/>
        <source>Forget this key database. Its folder is left as it is.</source>
        <translation>忘记此密钥数据库。其文件夹保持原样。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="835"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1378"/>
        <source>Move to Recycle Bin</source>
        <translation>移到回收站</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="837"/>
        <source>Remove this key database from the list. Its folder and keys stay in the Recycle Bin.</source>
        <translation>从列表中移除此密钥数据库。其文件夹和密钥保留在回收站中。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1161"/>
        <source>The edited key database path duplicates a previously existing one.</source>
        <translation>编辑后的密钥数据库路径与先前存在的路径重复。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1152"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1247"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1316"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1647"/>
        <source>Invalid Key Database Paths</source>
        <translation>无效的密钥数据库路径</translation>
    </message>
    <message>
        <source>Use this computer&apos;s default key database</source>
        <translation type="vanished">使用此计算机的默认密钥数据库</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="345"/>
        <source>Add Key Database</source>
        <translation>添加密钥数据库</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="347"/>
        <source>Add Key Database On This Computer</source>
        <translation>在此计算机上添加密钥数据库</translation>
    </message>
    <message>
        <source>The OpenPGP engine on this computer does not report a key database, so there is no default one to use.</source>
        <translation type="vanished">此计算机上的 OpenPGP 引擎未报告密钥数据库，因此没有默认的密钥数据库可用。</translation>
    </message>
    <message>
        <source>Always available on this computer, and always channel 0.</source>
        <translation type="vanished">始终在此计算机上可用，且始终为通道 0。</translation>
    </message>
    <message>
        <source>Always channel 0. Never included in a profile package: whoever opens your profile elsewhere gets their own.</source>
        <translation type="vanished">始终为通道 0。从不包含在配置文件包中：在其他地方打开您的配置文件的人会得到他们自己的。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="937"/>
        <source>This folder could not be resolved on this computer.</source>
        <translation>无法在此计算机上解析此文件夹。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="966"/>
        <source>No key databases of your own yet. One you add here is kept inside your profile and travels with it.</source>
        <translation>您还没有自己的密钥数据库。您在此添加的密钥数据库会保存在您的配置文件中并随其移动。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="968"/>
        <source>Kept inside your profile, and carried by a profile package.</source>
        <translation>保存在您的配置文件中，并由配置文件包携带。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="976"/>
        <source>Nothing here yet. A key database you add on this tab stays on this computer: a profile package never carries it, and it is always opened after the ones inside your profile.</source>
        <translation>这里还没有任何内容。您在此选项卡上添加的密钥数据库将保留在此计算机上：配置文件包绝不携带它，并且它总是在您配置文件中的密钥数据库之后打开。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="979"/>
        <source>Key databases outside your profile. They belong to this computer alone: a profile package never carries them, and they are always opened after the ones inside your profile.</source>
        <translation>您配置文件之外的密钥数据库。它们仅属于此计算机：配置文件包绝不携带它们，并且它们总是在您配置文件内的密钥数据库之后打开。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1007"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1203"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1296"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1610"/>
        <source>Currently, GpgFrontend supports a maximum of %1 key databases. Please remove an existing database to add a new one.</source>
        <translation>目前，GpgFrontend 最多支持 %1 个密钥数据库。请移除现有数据库以添加新的数据库。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1030"/>
        <source>A key database on this page already uses this computer&apos;s default key database folder. Remove it first, then turn this on.</source>
        <translation>此页面上的某个密钥数据库已使用此计算机的默认密钥数据库文件夹。请先将其移除，然后再开启此选项。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1053"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1365"/>
        <source>Key Database Required</source>
        <translation>需要密钥数据库</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1054"/>
        <source>GpgFrontend needs at least one key database. Add another one first, then turn this off.</source>
        <translation>GpgFrontend 至少需要一个密钥数据库。请先添加另一个，然后再关闭此选项。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1121"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1130"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1224"/>
        <source>Key Database Folder Already Exists</source>
        <translation>密钥数据库文件夹已存在</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1122"/>
        <source>A folder named &quot;%1&quot; is in the Recycle Bin. Restore it or delete it permanently, or choose another name.</source>
        <translation>回收站中已存在名为“%1”的文件夹。请将其还原或永久删除，或选择其他名称。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1131"/>
        <source>A folder named after &apos;%1&apos; is already there. Its contents are not ours to replace, so choose another name.</source>
        <translation>那里已有一个名为“%1”的文件夹。其中的内容不是我们可以替换的，请另选名称。</translation>
    </message>
    <message>
        <source>Failed to Rename Key Database Folder</source>
        <translation type="vanished">重命名密钥数据库文件夹失败</translation>
    </message>
    <message>
        <source>GpgFrontend could not rename the folder this key database is kept in. It may still be in use; try again after restarting GpgFrontend.</source>
        <translation type="vanished">GpgFrontend 无法重命名此密钥数据库所在的文件夹。该文件夹可能仍在使用中；请重启 GpgFrontend 后重试。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1153"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1248"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1317"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1648"/>
        <source>The edited key database path is not a valid path that GpgFrontend can use</source>
        <translation>编辑的密钥数据库路径不是 GpgFrontend 可以使用的有效路径</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1006"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1202"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1295"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1609"/>
        <source>Maximum Key Database Limit Reached</source>
        <translation>已达到密钥数据库上限</translation>
    </message>
    <message>
        <source>Currently, GpgFrontend supports a maximum of 8 key databases. Please remove an existing database to add a new one.</source>
        <translation type="vanished">目前，GpgFrontend 最多支持 8 个密钥数据库。要添加新数据库，请移除现有数据库。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1259"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1325"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1655"/>
        <source>The newly added key database path duplicates a previously existing one.</source>
        <translation>新添加的密钥数据库路径与先前存在的路径重复。</translation>
    </message>
    <message>
        <source>Invalid Key Database Path</source>
        <translation type="vanished">无效的密钥数据库路径</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="224"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="780"/>
        <source>Used when an operation does not explicitly select a key database.</source>
        <translation>用于操作未明确选择密钥数据库时。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="226"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="308"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="350"/>
        <source>Use as Default</source>
        <translation>设为默认</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="228"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="256"/>
        <source>Copy Folder Path</source>
        <translation>复制文件夹路径</translation>
    </message>
    <message>
        <source>Move Up</source>
        <translation type="vanished">上移</translation>
    </message>
    <message>
        <source>Move this key database up in the list</source>
        <translation type="vanished">在列表中上移此密钥数据库</translation>
    </message>
    <message>
        <source>Move Down</source>
        <translation type="vanished">下移</translation>
    </message>
    <message>
        <source>Move this key database down in the list</source>
        <translation type="vanished">在列表中下移此密钥数据库</translation>
    </message>
    <message>
        <source>Move to Top</source>
        <translation type="vanished">移到顶部</translation>
    </message>
    <message>
        <source>Move this key database to the top of the list</source>
        <translation type="vanished">将此密钥数据库移到列表顶部</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="230"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="253"/>
        <source>Open</source>
        <translation>打开</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="232"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="255"/>
        <source>Open this key database&apos;s folder in the file manager</source>
        <translation>在文件管理器中打开此密钥数据库的文件夹</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="233"/>
        <source>Edit</source>
        <translation>编辑</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="234"/>
        <source>Edit this key database</source>
        <translation>编辑此密钥数据库</translation>
    </message>
    <message>
        <source>Remove</source>
        <translation type="vanished">移除</translation>
    </message>
    <message>
        <source>Remove this key database from the list</source>
        <translation type="vanished">从列表中移除此密钥数据库</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="273"/>
        <source>Built-in Key Database</source>
        <translation>内置密钥数据库</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="275"/>
        <source>Key engine:</source>
        <translation>密钥引擎：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="281"/>
        <source>Key engine for the built-in database</source>
        <translation>内置数据库的密钥引擎</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="285"/>
        <source>Applies only to the built-in database. Other databases always open with their own engine.</source>
        <translation>仅适用于内置数据库。其他数据库始终使用各自的引擎打开。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="289"/>
        <source>Location:</source>
        <translation>位置：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="294"/>
        <source>Built-in key database location</source>
        <translation>内置密钥数据库位置</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="296"/>
        <source>Copy</source>
        <translation>复制</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="297"/>
        <source>Copy the full path</source>
        <translation>复制完整路径</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="299"/>
        <source>Copy the built-in key database location</source>
        <translation>复制内置密钥数据库位置</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="305"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="799"/>
        <source>Default</source>
        <translation>默认</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="311"/>
        <source>Use the built-in key database as default</source>
        <translation>将内置密钥数据库设为默认</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="315"/>
        <source>In Profile</source>
        <translation>配置文件内</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="317"/>
        <source>Local Only</source>
        <translation>仅本机</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="319"/>
        <source>Recycle Bin</source>
        <translation>回收站</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="325"/>
        <source>Key databases kept inside your profile</source>
        <translation>保存在您的配置文件内的密钥数据库</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="328"/>
        <source>Key databases removed from In Profile, with their keys still on this computer</source>
        <translation>已从“配置文件内”移除的密钥数据库，其密钥仍保存在此计算机上</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="332"/>
        <source>Key databases outside your profile. They never go to the Recycle Bin.</source>
        <translation>位于您的配置文件之外的密钥数据库。它们永远不会进入回收站。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="336"/>
        <source>These folders are no longer referenced by the current configuration. Their keys are still stored on this computer.</source>
        <translation>当前配置不再引用这些文件夹。其密钥仍存储在此计算机上。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="338"/>
        <source>Restore</source>
        <translation>还原</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="340"/>
        <source>Add this key database back to In Profile</source>
        <translation>将此密钥数据库重新添加到“配置文件内”</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="341"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1689"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1698"/>
        <source>Delete Permanently</source>
        <translation>永久删除</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="343"/>
        <source>Delete this folder and every key in it, now</source>
        <translation>立即删除此文件夹及其中的所有密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="352"/>
        <source>Use the selected key database as default</source>
        <translation>将所选密钥数据库设为默认</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="356"/>
        <source>Smart cards stay with the previous default database until GpgFrontend restarts. To move them sooner, apply this change, then use &quot;Restart All Gpg-Agents&quot; in the Smart Card Controller.</source>
        <translation>智能卡会一直使用之前的默认数据库，直到 GpgFrontend 重启。若要更早迁移，请应用此更改，然后在智能卡控制器中使用“重启所有 Gpg-Agent”。</translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="674"/>
        <source>%1: %n operation(s)</source>
        <translation>
            <numerusform>%1：%n 个操作</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="716"/>
        <source>The OpenPGP engine on this computer does not report a key database, so there is no built-in one to use.</source>
        <translation>此计算机上的 OpenPGP 引擎未报告密钥数据库，因此没有可用的内置数据库。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="728"/>
        <source>Always available on this computer, and always listed first.</source>
        <translation>始终在此计算机上可用，并始终列在最前面。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="729"/>
        <source>Always listed first. Never included in a profile package: whoever opens your profile elsewhere gets their own.</source>
        <translation>始终列在首位。从不包含在配置文件包中：在其他地方打开您的配置文件的人会获得自己的。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="743"/>
        <source>No engine in this build can open it.</source>
        <translation>此版本中没有任何引擎可以打开它。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1225"/>
        <source>A folder named &quot;%1&quot; already exists. It is in the Recycle Bin: restore it, or delete it permanently before adding a new one.</source>
        <translation>名为“%1”的文件夹已存在。它位于回收站中：请将其恢复，或在添加新文件夹前将其永久删除。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1379"/>
        <source>Remove &quot;%1&quot; from your key databases when you apply? Its folder and keys stay on this computer, in the Recycle Bin, where you can restore it.</source>
        <translation>应用时要从密钥数据库中移除“%1”吗？其文件夹和密钥仍会保留在此计算机的回收站中，您可以在那里恢复它。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1386"/>
        <source>Remove the reference to &quot;%1&quot; when you apply? Only the reference goes: its folder is not deleted, and does not go to the Recycle Bin.</source>
        <translation>应用时要移除对“%1”的引用吗？只会移除引用：其文件夹不会被删除，也不会进入回收站。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1556"/>
        <source>Unknown</source>
        <translation>未知</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1561"/>
        <source>Neither engine&apos;s files are in this folder. You are asked which engine to open it with when you restore it.</source>
        <translation>两个引擎的文件都不在此文件夹中。恢复时，系统会询问您使用哪个引擎打开它。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1599"/>
        <source>Key Database Name Taken</source>
        <translation>密钥数据库名称已被占用</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1600"/>
        <source>A key database named &quot;%1&quot; is already in the list. Rename or remove that one first, then restore this folder.</source>
        <translation>列表中已存在名为“%1”的密钥数据库。请先重命名或移除该数据库，然后再恢复此文件夹。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1624"/>
        <source>Choose an Engine</source>
        <translation>选择引擎</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1625"/>
        <source>GpgFrontend cannot tell which engine wrote &quot;%1&quot;. Open it with:</source>
        <translation>GpgFrontend 无法判断“%1”是由哪个引擎写入的。请使用以下引擎打开：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1637"/>
        <source>Engine Not Available</source>
        <translation>引擎不可用</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1638"/>
        <source>&quot;%1&quot; was written by %2, which this build of GpgFrontend cannot open.</source>
        <translation>“%1”由 %2 写入，此版本的 GpgFrontend 无法打开。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1690"/>
        <source>Delete &quot;%1&quot; and everything in it?</source>
        <translation>删除“%1”及其中的所有内容？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1693"/>
        <source>All keys in this folder, including secret keys, are deleted immediately. This cannot be undone, and Cancel in Settings does not bring them back.</source>
        <translation>此文件夹中的所有密钥（包括私钥）将被立即删除。此操作无法撤销，在设置中取消也不会恢复它们。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1711"/>
        <source>Deleting Key Database Folder</source>
        <translation>正在删除密钥数据库文件夹</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1738"/>
        <source>Key database folder deleted.</source>
        <translation>密钥数据库文件夹已删除。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1742"/>
        <source>Folder Not Deleted</source>
        <translation>文件夹未删除</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1743"/>
        <source>&quot;%1&quot; was only partly deleted.</source>
        <translation>“%1”仅被部分删除。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1744"/>
        <source>&quot;%1&quot; was not deleted.</source>
        <translation>“%1”未被删除。</translation>
    </message>
    <message>
        <source>The specified key database path points to an existing file. Please specify a path that does not exist or points to a directory.</source>
        <translation type="vanished">指定的密钥数据库路径指向一个已存在的文件。请指定一个不存在或指向目录的路径。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1233"/>
        <source>Failed to Create Key Database Directory</source>
        <translation>创建密钥数据库目录失败</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1234"/>
        <source>GpgFrontend failed to create a directory at the specified key database path. Please check the path and your permissions.</source>
        <translation>GpgFrontend 在指定的密钥数据库路径创建目录失败。请检查路径和您的权限。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1366"/>
        <source>GpgFrontend needs at least one key database, so the last one cannot be removed.</source>
        <translation>GpgFrontend 至少需要一个密钥数据库，因此无法移除最后一个。</translation>
    </message>
    <message>
        <source>Confirm Deletion</source>
        <translation type="vanished">确认删除</translation>
    </message>
    <message>
        <source>Are you sure you want to remove the selected key database from the list?</source>
        <translation type="vanished">你确定要从列表中移除选中的密钥数据库吗？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1638"/>
        <source>Removed from your key databases, and moved here when you press OK. Restore keeps it where it was.</source>
        <translation>已从您的密钥数据库中移除，并在您按“确定”后移至此处。恢复后会保留在其原位置。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1796"/>
        <source>It is removed from your key databases now, without waiting for OK.</source>
        <translation>它现在就会从您的密钥数据库中移除，无需等待按“确定”。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1815"/>
        <source>Your saved key database list could not be read. Press OK in Settings first, then delete &quot;%1&quot; from the Recycle Bin.</source>
        <translation>无法读取您保存的密钥数据库列表。请先在设置中按“确定”，然后从回收站中删除“%1”。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="1867"/>
        <source>The current configuration still refers to this folder.</source>
        <translation>当前配置仍引用此文件夹。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::KeyDetailsDialog</name>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyDetailsDialog.cpp" line="73"/>
        <source>KeyPair</source>
        <translation>密钥对</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyDetailsDialog.cpp" line="86"/>
        <source>UIDs</source>
        <translation>UID</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyDetailsDialog.cpp" line="92"/>
        <source>Photo IDs</source>
        <translation>头像</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyDetailsDialog.cpp" line="97"/>
        <source>Keychain</source>
        <translation>钥匙链</translation>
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
        <translation>密钥详情</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::KeyGenProfileEditDialog</name>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenProfileEditDialog.cpp" line="53"/>
        <source>Add a subkey</source>
        <translation>添加子密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenProfileEditDialog.cpp" line="60"/>
        <source>New Profile</source>
        <translation>新建配置文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenProfileEditDialog.cpp" line="60"/>
        <source>Edit Profile</source>
        <translation>编辑配置文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenProfileEditDialog.cpp" line="72"/>
        <source>optional: what the profile is for</source>
        <translation>可选：配置文件的用途</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenProfileEditDialog.cpp" line="86"/>
        <source>Name</source>
        <translation>名称</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenProfileEditDialog.cpp" line="87"/>
        <source>Description</source>
        <translation>描述</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenProfileEditDialog.cpp" line="108"/>
        <source>Profile</source>
        <translation>配置文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenProfileEditDialog.cpp" line="109"/>
        <source>Primary key</source>
        <translation>主密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenProfileEditDialog.cpp" line="110"/>
        <source>Subkey</source>
        <translation>子密钥</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::KeyGenerateDialog</name>
    <message>
        <source>Custom</source>
        <translation type="vanished">自定义</translation>
    </message>
    <message>
        <source>3 Months</source>
        <translation type="vanished">3个月</translation>
    </message>
    <message>
        <source>6 Months</source>
        <translation type="vanished">6个月</translation>
    </message>
    <message>
        <source>1 Year</source>
        <translation type="vanished">1年</translation>
    </message>
    <message>
        <source>2 Years</source>
        <translation type="vanished">2年</translation>
    </message>
    <message>
        <source>5 Years</source>
        <translation type="vanished">5年</translation>
    </message>
    <message>
        <source>10 Years</source>
        <translation type="vanished">10年</translation>
    </message>
    <message>
        <source>Non Expired</source>
        <translation type="vanished">不过期</translation>
    </message>
    <message>
        <source>Primary Key Only</source>
        <translation type="vanished">仅主密钥</translation>
    </message>
    <message>
        <source>Primary Key With Subkey</source>
        <translation type="vanished">主密钥附带子密钥</translation>
    </message>
    <message>
        <source>Name</source>
        <translation type="vanished">名称</translation>
    </message>
    <message>
        <source>Email</source>
        <translation type="vanished">电子邮件</translation>
    </message>
    <message>
        <source>Comment</source>
        <translation type="vanished">注释</translation>
    </message>
    <message>
        <source>Key Database</source>
        <translation type="vanished">密钥数据库</translation>
    </message>
    <message>
        <source>Algorithm</source>
        <translation type="vanished">算法</translation>
    </message>
    <message>
        <source>Combination</source>
        <translation type="vanished">组合</translation>
    </message>
    <message>
        <source>Profile</source>
        <translation type="vanished">配置文件</translation>
    </message>
    <message>
        <source>Validity Period</source>
        <translation type="vanished">有效期</translation>
    </message>
    <message>
        <source>Save Profile</source>
        <translation type="vanished">保存配置文件</translation>
    </message>
    <message>
        <source>Save current configuration as a new profile</source>
        <translation type="vanished">将当前配置保存为新的配置文件</translation>
    </message>
    <message>
        <source>Delete Profile</source>
        <translation type="vanished">删除配置文件</translation>
    </message>
    <message>
        <source>Delete current selected profile</source>
        <translation type="vanished">删除当前选中的配置文件</translation>
    </message>
    <message>
        <source>Basic</source>
        <translation type="vanished">基本</translation>
    </message>
    <message>
        <source>Save</source>
        <translation type="vanished">保存</translation>
    </message>
    <message>
        <source>Delete</source>
        <translation type="vanished">删除</translation>
    </message>
    <message>
        <source>Name must not be empty.</source>
        <translation type="vanished">名称不能为空。</translation>
    </message>
    <message>
        <source>Reset To Default</source>
        <translation type="vanished">重置为默认</translation>
    </message>
    <message>
        <source>Reset profile list to default configuration</source>
        <translation type="vanished">将配置列表重置为默认配置</translation>
    </message>
    <message>
        <source>Fill in a random anonymous identity (for throwaway or test keys)</source>
        <translation type="vanished">填写随机匿名身份（用于一次性或测试密钥）</translation>
    </message>
    <message>
        <source>Reset</source>
        <translation type="vanished">重置</translation>
    </message>
    <message>
        <source>Key Length</source>
        <translation type="vanished">密钥长度</translation>
    </message>
    <message>
        <source>Second Algorithm</source>
        <translation type="vanished">次级算法</translation>
    </message>
    <message>
        <source>Second Key Length</source>
        <translation type="vanished">次级密钥长度</translation>
    </message>
    <message>
        <source>Key Format</source>
        <translation type="vanished">密钥格式</translation>
    </message>
    <message>
        <source>Usage</source>
        <translation type="vanished">用法</translation>
    </message>
    <message>
        <source>v4 (Compatible)</source>
        <translation type="vanished">v4（兼容）</translation>
    </message>
    <message>
        <source>v6 (Modern)</source>
        <translation type="vanished">v6（现代）</translation>
    </message>
    <message>
        <source>Encrypt</source>
        <translation type="vanished">加密</translation>
    </message>
    <message>
        <source>Sign</source>
        <translation type="vanished">签名</translation>
    </message>
    <message>
        <source>Authentication</source>
        <translation type="vanished">认证</translation>
    </message>
    <message>
        <source>No Passphrase</source>
        <translation type="vanished">无密码</translation>
    </message>
    <message>
        <source>Expire Date</source>
        <translation type="vanished">到期日期</translation>
    </message>
    <message>
        <source>Easy Mode</source>
        <translation type="vanished">简单模式</translation>
    </message>
    <message>
        <source>Primary Key</source>
        <translation type="vanished">主密钥</translation>
    </message>
    <message>
        <source>Subkey</source>
        <translation type="vanished">子密钥</translation>
    </message>
    <message>
        <source>Generate</source>
        <translation type="vanished">生成</translation>
    </message>
    <message>
        <source>%1 Engine Version: %2</source>
        <translation type="vanished">%1 引擎版本: %2</translation>
    </message>
    <message>
        <source>If subkey is specified, it will be generated together with the primary key. Therefore, you may need to enter the passphrase additionally for the subkey generation.</source>
        <translation type="vanished">如果指定了子密钥，它将与主密钥一起生成。因此，您可能需要为子密钥的生成额外输入口令。</translation>
    </message>
    <message>
        <source>Supported Primary Key Algorithms: </source>
        <translation type="vanished">受支持的主密钥算法：</translation>
    </message>
    <message>
        <source>Supported Subkey Algorithms: </source>
        <translation type="vanished">受支持的子密钥算法：</translation>
    </message>
    <message>
        <source>Please select a key algorithm and configure the parameters as needed.</source>
        <translation type="vanished">请选择密钥算法并根据需要配置参数。</translation>
    </message>
    <message>
        <source>Generate Key</source>
        <translation type="vanished">生成密钥</translation>
    </message>
    <message>
        <source>Name must contain at least five characters.</source>
        <translation type="vanished">名称必须至少包含五个字符。</translation>
    </message>
    <message>
        <source>Name and comment must not contain the characters &apos;(&apos;, &apos;)&apos;, &apos;&lt;&apos;, &apos;&gt;&apos; or control characters.</source>
        <translation type="vanished">名称和注释不得包含字符 &apos;(&apos;, &apos;)&apos;, &apos;&lt;&apos;, &apos;&gt;&apos; 或控制字符。</translation>
    </message>
    <message>
        <source>Please give a valid email address.</source>
        <translation type="vanished">请使用一个有效的电子邮件地址。</translation>
    </message>
    <message>
        <source>Please give a valid primary key algorithm.</source>
        <translation type="vanished">请选择一个有效的主密钥算法。</translation>
    </message>
    <message>
        <source>Time to primary key expiration must not be less than 120 seconds.</source>
        <translation type="vanished">距离主密钥到期时间不得少于 120 秒。</translation>
    </message>
    <message>
        <source>Please give a valid subkey algorithm.</source>
        <translation type="vanished">请选择一个有效的子密钥算法。</translation>
    </message>
    <message>
        <source>Time to subkey expiration must not be less than 120 seconds.</source>
        <translation type="vanished">距离子密钥到期时间不得少于 120 秒。</translation>
    </message>
    <message>
        <source>Success</source>
        <translation type="vanished">成功</translation>
    </message>
    <message>
        <source>Key generation completed successfully.</source>
        <translation type="vanished">密钥生成成功。</translation>
    </message>
    <message>
        <source>Error</source>
        <translation type="vanished">错误</translation>
    </message>
    <message>
        <source>Unknown error occurred</source>
        <translation type="vanished">发生未知错误</translation>
    </message>
    <message>
        <source>Generating</source>
        <translation type="vanished">生成中</translation>
    </message>
    <message>
        <source>ECC</source>
        <translation type="vanished">ECC</translation>
    </message>
    <message>
        <source>Post-Quantum</source>
        <translation type="vanished">后量子</translation>
    </message>
    <message>
        <source>Please enter profile name:</source>
        <translation type="vanished">请输入配置文件名称：</translation>
    </message>
    <message>
        <source>Notice</source>
        <translation type="vanished">提示</translation>
    </message>
    <message>
        <source>Profile was not saved: Name cannot be empty.</source>
        <translation type="vanished">配置文件未保存：名称不能为空。</translation>
    </message>
    <message>
        <source>The profile name &apos;Custom&apos; is reserved. Please choose another name.</source>
        <translation type="vanished">“自定义”是保留配置文件名称，请选择其他名称。</translation>
    </message>
    <message>
        <source>Profile was not saved: Name cannot be longer than %1 characters.</source>
        <translation type="vanished">配置文件未保存：名称长度不能超过 %1 个字符。</translation>
    </message>
    <message>
        <source>Profile was not saved: Name already exists.</source>
        <translation type="vanished">配置文件未保存：名称已存在。</translation>
    </message>
    <message>
        <source>The &apos;Custom&apos; profile cannot be deleted.</source>
        <translation type="vanished">“自定义” 配置文件无法删除。</translation>
    </message>
    <message>
        <source>Selected profile does not exist.</source>
        <translation type="vanished">所选配置文件不存在。</translation>
    </message>
    <message>
        <source>Are you sure you want to delete the profile &apos;%1&apos;?</source>
        <translation type="vanished">确定要删除配置文件“%1”吗？</translation>
    </message>
    <message>
        <source>Are you sure you want to reset the easy profile configuration to default? This action cannot be undone.</source>
        <translation type="vanished">确定要将简易配置重置为默认值吗？此操作无法撤销。</translation>
    </message>
    <message>
        <source>Post-quantum algorithms require the v6 key format.</source>
        <translation type="vanished">后量子算法需要使用 v6 密钥格式。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::KeyGenerateWizard</name>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="75"/>
        <source>Generate</source>
        <translation>生成</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="90"/>
        <source>Generate Key</source>
        <translation>生成密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="139"/>
        <source>Who is this key for? Others see this name and address when they look up your key.</source>
        <translation>此密钥供谁使用？他人查询你的密钥时会看到此名称和地址。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="146"/>
        <source>for example: Alex Doe</source>
        <translation>例如：Alex Doe</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="149"/>
        <source>optional: alex@example.com</source>
        <translation>可选：alex@example.com</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="152"/>
        <source>optional: Work</source>
        <translation>可选：工作</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="171"/>
        <source>Name</source>
        <translation>名称</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="172"/>
        <source>Email</source>
        <translation>电子邮件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="173"/>
        <source>Comment</source>
        <translation>注释</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="179"/>
        <source>Fill In Anonymously</source>
        <translation>匿名填写</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="183"/>
        <source>Makes up a name and an address that reach nobody, from the pattern in Settings.</source>
        <translation>根据设置中的模式编造一个无法联系到任何人的名称和地址。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="214"/>
        <source>The key is saved in the key database &quot;%1&quot;.</source>
        <translation>密钥将保存在密钥数据库 &quot;%1&quot; 中。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="229"/>
        <source>Choose what kind of key to make. If you are unsure, keep the recommended one.</source>
        <translation>选择要生成的密钥类型。如果不确定，请保留推荐选项。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="243"/>
        <source>Recommended</source>
        <translation>推荐</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="260"/>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="600"/>
        <source>Choose…</source>
        <translation>选择…</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="278"/>
        <source>ECC</source>
        <translation>ECC</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="279"/>
        <source>Post-Quantum</source>
        <translation>后量子</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="285"/>
        <source>Other profile</source>
        <translation>其他配置文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="288"/>
        <source>Profiles are kept in Settings, under Key Generation. For every choice by hand, turn on Expert Mode.</source>
        <translation>配置文件保存在“设置”的“密钥生成”下。若要手动进行每一项选择，请开启专家模式。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="292"/>
        <source>Advanced options</source>
        <translation>高级选项</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="328"/>
        <source>Choose every algorithm, key length, usage and expiry yourself, or start from a profile and change what you need.</source>
        <translation>自行选择算法、密钥长度、用法和过期时间，或从配置文件开始并按需修改。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="337"/>
        <source>Custom</source>
        <translation>自定义</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="346"/>
        <source>Start from</source>
        <translation>起始于</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="357"/>
        <source>Primary key</source>
        <translation>主密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="369"/>
        <source>v4 (Compatible)</source>
        <translation>v4（兼容）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="370"/>
        <source>v6 (Modern)</source>
        <translation>v6（现代）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="371"/>
        <source>Key format</source>
        <translation>密钥格式</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="376"/>
        <source>Add a subkey</source>
        <translation>添加子密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="382"/>
        <source>A separate key under the primary one, usually for encryption, so it can be replaced without changing your identity.</source>
        <translation>主密钥下的独立密钥，通常用于加密，因此可在不更改身份的情况下替换。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="392"/>
        <source>Save as Profile…</source>
        <translation>保存为配置文件…</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="421"/>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="425"/>
        <source>Expert Mode</source>
        <translation>专家模式</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="423"/>
        <source>Choose every algorithm, key length, usage and expiry yourself.</source>
        <translation>自行选择所有算法、密钥长度、用法和有效期。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="477"/>
        <source>Decide how long the key is valid and how its secret part is protected.</source>
        <translation>决定密钥的有效期以及如何保护其私钥部分。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="487"/>
        <source>A key that expires stops being usable on its own if you lose it. You can extend it at any time before then.</source>
        <translation>密钥过期后会自行失效；若你丢失密钥，也将无法使用。在此之前，你可以随时延长有效期。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="490"/>
        <source>Valid for</source>
        <translation>有效期</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="497"/>
        <source>Protect the secret key with a passphrase</source>
        <translation>使用口令保护私钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="503"/>
        <source>GnuPG asks for the passphrase in a window of its own while the key is generated.</source>
        <translation>生成密钥时，GnuPG 会在独立窗口中要求输入口令。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="505"/>
        <source>You are asked for the passphrase while the key is generated.</source>
        <translation>生成密钥时，系统会要求您输入口令。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="509"/>
        <source>With a subkey it may be asked for twice: once for each key.</source>
        <translation>如果包含子密钥，可能会要求输入两次口令：每个密钥各一次。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="516"/>
        <source>Without a passphrase, anyone who obtains the secret key file can sign and decrypt as you.</source>
        <translation>如果不设置口令，任何获得私钥文件的人都能以您的身份签名和解密。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="519"/>
        <source>Protection</source>
        <translation>保护</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="542"/>
        <source>Check the details, then generate the key.</source>
        <translation>检查详细信息，然后生成密钥。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="633"/>
        <source>Custom (Expert Mode)</source>
        <translation>自定义（专家模式）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="683"/>
        <source>Post-quantum algorithms require the v6 key format.</source>
        <translation>后量子算法需要 v6 密钥格式。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="700"/>
        <source>Save as Profile</source>
        <translation>保存为配置文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="701"/>
        <source>A name for these choices, to find them again in the profile list:</source>
        <translation>为这些选择命名，以便在配置文件列表中再次找到：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateWizard.cpp" line="707"/>
        <source>Profile Not Saved</source>
        <translation>配置文件未保存</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::KeyGenerationTab</name>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="138"/>
        <source>&amp;New…</source>
        <translation>&amp;新建…</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="139"/>
        <source>&amp;Edit…</source>
        <translation>&amp;编辑…</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="140"/>
        <source>D&amp;uplicate</source>
        <translation>复&amp;制</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="141"/>
        <source>Set as &amp;Default</source>
        <translation>设为&amp;默认</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="142"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="720"/>
        <source>&amp;Hide</source>
        <translation>&amp;隐藏</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="143"/>
        <source>De&amp;lete</source>
        <translation>删&amp;除</translation>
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
        <translation>快速生成</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="151"/>
        <source>Profiles</source>
        <translation>配置文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="180"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="186"/>
        <source>Default key profile</source>
        <translation>默认密钥配置文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="189"/>
        <source>Preselected in the key generation wizard and used by Quick Generate.</source>
        <translation>在密钥生成向导中预选，并用于快速生成。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="199"/>
        <source>Quick Generate identity</source>
        <translation>快速生成身份</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="218"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="219"/>
        <source>optional</source>
        <translation>可选</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="223"/>
        <source>&amp;Name pattern:</source>
        <translation>&amp;名称模式：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="225"/>
        <source>&amp;Email pattern:</source>
        <translation>&amp;电子邮件模式：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="227"/>
        <source>C&amp;omment pattern:</source>
        <translation>注&amp;释模式：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="243"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="244"/>
        <source>Generate another example</source>
        <translation>生成另一个示例</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="247"/>
        <source>Preview:</source>
        <translation>预览：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="257"/>
        <source>Placeholders</source>
        <translation>占位符</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="264"/>
        <source>Restore Default Patterns</source>
        <translation>恢复默认模式</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="267"/>
        <source>Puts the name, email and comment patterns back as they were. The default key profile and the profiles are not changed.</source>
        <translation>将名称、电子邮件和注释模式恢复为原来的设置。默认密钥配置文件及配置文件不会更改。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="345"/>
        <source>More</source>
        <translation>更多</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="346"/>
        <source>More actions for the selected profile</source>
        <translation>所选配置文件的更多操作</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="373"/>
        <source>Profile</source>
        <translation>配置文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="373"/>
        <source>Status</source>
        <translation>状态</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="425"/>
        <source>Signing:</source>
        <translation>签名：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="426"/>
        <source>Encryption:</source>
        <translation>加密：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="427"/>
        <source>Valid for:</source>
        <translation>有效期：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="428"/>
        <source>Availability:</source>
        <translation>可用性：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="442"/>
        <source>Selected profile</source>
        <translation>选定的配置文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="454"/>
        <source>Restore Built-in Profiles…</source>
        <translation>恢复内置配置文件…</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="457"/>
        <source>Adds back the profiles GpgFrontend comes with that are missing. Your own profiles, and changes to the built-in ones, are kept.</source>
        <translation>重新添加 GpgFrontend 自带但缺失的配置文件。您自己的配置文件以及对内置配置文件的更改将保留。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="600"/>
        <source>Default</source>
        <translation>默认</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="601"/>
        <source>Hidden</source>
        <translation>隐藏</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="602"/>
        <source>Unavailable</source>
        <translation>不可用</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="603"/>
        <source>Offered</source>
        <translation>已提供</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="649"/>
        <source>&quot;%1&quot; cannot be made in the current key database or is hidden, so Quick Generate will ask before using another.</source>
        <translation>“%1”无法在当前密钥数据库中创建或已被隐藏，因此快速生成在使用其他配置文件前会先询问。</translation>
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
        <translation>%1 %2 无法生成 %3。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="700"/>
        <source>Hidden by you, and not available here: %1</source>
        <translation>已被你隐藏，且在此不可用：%1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="701"/>
        <source>Not available here: %1</source>
        <translation>在此不可用：%1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="703"/>
        <source>Hidden by you; it could be made here.</source>
        <translation>已被你隐藏；可在此创建。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="705"/>
        <source>Offered in the wizard under Advanced options.</source>
        <translation>在向导的“高级”选项中提供。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="709"/>
        <source>Offered in the wizard as &quot;%1&quot;.</source>
        <translation>在向导中作为“%1”提供。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="714"/>
        <source>The default. %1</source>
        <translation>默认。%1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="720"/>
        <source>&amp;Show</source>
        <translation>&amp;显示</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="726"/>
        <source>This is the default profile. Choose another default first.</source>
        <translation>这是默认配置文件。请先选择另一个默认配置文件。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="741"/>
        <source>The current key database cannot make this profile, so it cannot be edited here.</source>
        <translation>当前密钥数据库无法生成此配置文件，因此无法在此编辑。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="747"/>
        <source>This is already the default.</source>
        <translation>这已经是默认配置文件。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="750"/>
        <source>Only a profile the wizard offers can be the default.</source>
        <translation>只有向导提供的配置文件才能设为默认。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="768"/>
        <source>Addresses made with {tld} end in a reserved domain (.test, .example or .invalid): no mail can reach them.</source>
        <translation>使用 {tld} 生成的地址以保留域名（.test、.example 或 .invalid）结尾：邮件无法送达。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="774"/>
        <source>No example: a pattern above has a problem.</source>
        <translation>没有示例：上面的某个模式有问题。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="890"/>
        <source>Delete Profile</source>
        <translation>删除配置文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="891"/>
        <source>Delete the profile &quot;%1&quot;? Keys made with it are not affected.</source>
        <translation>删除配置文件“%1”？用它创建的密钥不受影响。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="923"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="928"/>
        <source>Restore Defaults</source>
        <translation>恢复默认值</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="924"/>
        <source>Every profile GpgFrontend comes with is already in the list.</source>
        <translation>GpgFrontend 自带的每个配置文件都已在列表中。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="930"/>
        <source>Add back 1 missing built-in profile? Your own profiles stay as they are.</source>
        <translation>是否重新添加 1 个缺失的内置配置文件？你自己的配置文件保持不变。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="932"/>
        <source>Add back %1 missing built-in profiles? Your own profiles stay as they are.</source>
        <translation>是否重新添加 %1 个缺失的内置配置文件？你自己的配置文件保持不变。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::KeyGroupCreationDialog</name>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupCreationDialog.cpp" line="103"/>
        <source>Create</source>
        <translation>创建</translation>
    </message>
    <message>
        <source>A Key Group is a collection of keys. It allows you to encrypt data for multiple recipients at once by grouping their public keys together.</source>
        <translation type="vanished">密钥组是密钥的集合，通过将多个接收者的公钥组合在一起，可以同时为多个接收者加密数据。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupCreationDialog.cpp" line="58"/>
        <source>Engineering Team</source>
        <translation>工程团队</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupCreationDialog.cpp" line="61"/>
        <location filename="../../../../src/ui/dialog/KeyGroupCreationDialog.cpp" line="64"/>
        <source>Optional</source>
        <translation>可选</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupCreationDialog.cpp" line="66"/>
        <source>Create a Key Group</source>
        <translation>创建密钥组</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupCreationDialog.cpp" line="72"/>
        <source>Encrypting to a key group encrypts to every key it contains.</source>
        <translation>对密钥组加密将加密其包含的每一个密钥。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupCreationDialog.cpp" line="92"/>
        <source>Name</source>
        <translation>名称</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupCreationDialog.cpp" line="94"/>
        <source>Email</source>
        <translation>电子邮件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupCreationDialog.cpp" line="96"/>
        <source>Comment</source>
        <translation>注释</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupCreationDialog.cpp" line="104"/>
        <source>Cancel</source>
        <translation>取消</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupCreationDialog.cpp" line="52"/>
        <source>New Key Group</source>
        <translation>新建密钥组</translation>
    </message>
    <message>
        <source>Name must contain at least five characters.</source>
        <translation type="vanished">名称必须至少包含五个字符。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::KeyGroupEditDialog</name>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupEditDialog.cpp" line="44"/>
        <source>Edit Key Group</source>
        <translation>编辑密钥组</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupEditDialog.cpp" line="52"/>
        <source>Edit Key Group Details</source>
        <translation>编辑密钥组详细信息</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupEditDialog.cpp" line="58"/>
        <source>These details only name the group. Changing them does not affect which keys belong to it.</source>
        <translation>这些详细信息仅用于命名密钥组。更改它们不会影响哪些密钥属于该组。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupEditDialog.cpp" line="75"/>
        <source>Name</source>
        <translation>名称</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupEditDialog.cpp" line="77"/>
        <source>Email</source>
        <translation>电子邮件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupEditDialog.cpp" line="79"/>
        <source>Comment</source>
        <translation>注释</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupEditDialog.cpp" line="86"/>
        <source>Save</source>
        <translation>保存</translation>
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
        <translation type="vanished">密钥组</translation>
    </message>
    <message>
        <source>Default</source>
        <translation type="vanished">默认</translation>
    </message>
    <message>
        <source>Key(s) in Key Group: </source>
        <translation type="vanished">密钥组中的密钥: </translation>
    </message>
    <message>
        <source>Key(s) in Key Database: </source>
        <translation type="vanished">密钥数据库中的密钥: </translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupManageDialog.cpp" line="100"/>
        <source>Key Group Management</source>
        <translation>密钥组管理</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupManageDialog.cpp" line="130"/>
        <source>Encrypting to this group encrypts to every key it contains, including the members of any group nested inside it.</source>
        <translation>加密到此密钥组将加密到它所包含的每个密钥，包括嵌套在其中的任何密钥组的成员。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupManageDialog.cpp" line="140"/>
        <source>Close</source>
        <translation>关闭</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupManageDialog.cpp" line="179"/>
        <source>Edit…</source>
        <translation>编辑…</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupManageDialog.cpp" line="181"/>
        <source>Change the name, email and comment of this key group.</source>
        <translation>更改此密钥组的名称、电子邮件和注释。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupManageDialog.cpp" line="187"/>
        <source>Delete Group…</source>
        <translation>删除密钥组…</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupManageDialog.cpp" line="189"/>
        <source>Delete this key group. The keys in it are not touched.</source>
        <translation>删除此密钥组。其中的密钥不受影响。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupManageDialog.cpp" line="213"/>
        <source>Filter members</source>
        <translation>筛选成员</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupManageDialog.cpp" line="241"/>
        <source>This group has no members yet.

Check keys on the right and press Add.</source>
        <translation>此组尚无成员。

勾选右侧的密钥，然后点击添加。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupManageDialog.cpp" line="269"/>
        <source>Members</source>
        <translation>成员</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupManageDialog.cpp" line="284"/>
        <source>Add</source>
        <translation>添加</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupManageDialog.cpp" line="287"/>
        <source>Add the keys checked on the right to this group.</source>
        <translation>将右侧勾选的密钥添加到此组。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupManageDialog.cpp" line="292"/>
        <source>Remove</source>
        <translation>移除</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupManageDialog.cpp" line="295"/>
        <source>Remove the members checked on the left from this group.</source>
        <translation>从左侧勾选的成员中移除该组。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupManageDialog.cpp" line="324"/>
        <source>Available</source>
        <translation>可用</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupManageDialog.cpp" line="348"/>
        <source>Every key that can be added is already in this group.</source>
        <translation>所有可添加的密钥已在此组中。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupManageDialog.cpp" line="356"/>
        <source>Available Keys</source>
        <translation>可用密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupManageDialog.cpp" line="423"/>
        <source>created %1</source>
        <translation>创建于 %1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupManageDialog.cpp" line="477"/>
        <location filename="../../../../src/ui/dialog/KeyGroupManageDialog.cpp" line="498"/>
        <location filename="../../../../src/ui/dialog/KeyGroupManageDialog.cpp" line="626"/>
        <source>Some Keys Failed</source>
        <translation>部分密钥操作失败</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupManageDialog.cpp" line="478"/>
        <source>Some keys could not be added to the group:
%1</source>
        <translation>一些密钥无法被添加到密钥组:
%1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupManageDialog.cpp" line="499"/>
        <location filename="../../../../src/ui/dialog/KeyGroupManageDialog.cpp" line="627"/>
        <source>Some keys could not be removed from the group:
%1</source>
        <translation>一些密钥无法从组中移除：
%1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupManageDialog.cpp" line="534"/>
        <source>Update Failed</source>
        <translation>更新失败</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupManageDialog.cpp" line="535"/>
        <source>This key group could not be updated.</source>
        <translation>此密钥组无法更新。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupManageDialog.cpp" line="560"/>
        <source>Delete Key Group</source>
        <translation>删除密钥组</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupManageDialog.cpp" line="573"/>
        <source>Delete Failed</source>
        <translation>删除失败</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupManageDialog.cpp" line="574"/>
        <source>This key group could not be deleted.</source>
        <translation>此密钥组无法删除。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupManageDialog.cpp" line="618"/>
        <source>Remove from Group</source>
        <translation>从组中移除</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupManageDialog.cpp" line="633"/>
        <source>Manage Group…</source>
        <translation>管理密钥组…</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupManageDialog.cpp" line="638"/>
        <source>Key Details…</source>
        <translation>密钥详情…</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupManageDialog.cpp" line="661"/>
        <source>This Key Group contains some invalid keys:

%1

These keys are no longer available. Do you want to remove them from the group?</source>
        <translation>这个密钥组有一些无效密钥:

%1

这些密钥不再可用. 您是否希望从密钥组移除这些密钥?</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupManageDialog.cpp" line="667"/>
        <source>Invalid Keys in Group</source>
        <translation>密钥组中的无效密钥</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::KeyGroupMetadataRules</name>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupMetadataRules.cpp" line="68"/>
        <source>Name must contain at least five characters.</source>
        <translation>名称必须至少包含五个字符。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupMetadataRules.cpp" line="73"/>
        <source>Email does not look like an address. Leave it empty if the group has none.</source>
        <translation>电子邮件格式不正确。如果该组没有电子邮件地址，请留空。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupMetadataRules.cpp" line="85"/>
        <source>This group is empty.</source>
        <translation>此组为空。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupMetadataRules.cpp" line="95"/>
        <source>1 key</source>
        <translation>1个密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupMetadataRules.cpp" line="97"/>
        <source>%1 keys</source>
        <translation>%1个密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupMetadataRules.cpp" line="102"/>
        <source>1 nested group</source>
        <translation>1个嵌套组</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupMetadataRules.cpp" line="105"/>
        <source>%1 nested groups</source>
        <translation>%1个嵌套组</translation>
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
        <translation>1个成员已不在您的密钥环中。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupMetadataRules.cpp" line="124"/>
        <source>%1 members are no longer in your keyring.</source>
        <translation>%1个成员已不在您的密钥环中。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupMetadataRules.cpp" line="137"/>
        <source>1 checked key will be added to this group.</source>
        <translation>1个已选中的密钥将被添加到此组。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupMetadataRules.cpp" line="140"/>
        <source>%1 checked keys will be added to this group.</source>
        <translation>将向此密钥组添加 %1 个已选中的密钥。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupMetadataRules.cpp" line="148"/>
        <source>Delete the key group &quot;%1&quot;?

The group is removed. The keys in it are not touched and stay in your keyring.</source>
        <translation>删除密钥组 &quot;%1&quot;？

该密钥组将被删除。其中的密钥不受影响，仍保留在您的密钥环中。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeyGroupMetadataRules.cpp" line="156"/>
        <source>It is also a member of: %1. Those groups will lose it.</source>
        <translation>它也是以下密钥组的成员：%1。这些密钥组将失去它。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::KeyImportDetailDialog</name>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyImportDetailDialog.cpp" line="52"/>
        <location filename="../../../../src/ui/dialog/import_export/KeyImportDetailDialog.cpp" line="73"/>
        <source>Key Import Details</source>
        <translation>密钥导入详细信息</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyImportDetailDialog.cpp" line="53"/>
        <source>No keys found to import</source>
        <translation>找不到要导入的密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyImportDetailDialog.cpp" line="168"/>
        <location filename="../../../../src/ui/dialog/import_export/KeyImportDetailDialog.cpp" line="182"/>
        <source>Considered</source>
        <translation>已考虑</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyImportDetailDialog.cpp" line="169"/>
        <source>Imported</source>
        <translation>已导入</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyImportDetailDialog.cpp" line="171"/>
        <source>Not Imported</source>
        <translation>未导入</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyImportDetailDialog.cpp" line="175"/>
        <source>New Revocations</source>
        <translation>新的吊销</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyImportDetailDialog.cpp" line="221"/>
        <source>Name</source>
        <translation>名称</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyImportDetailDialog.cpp" line="221"/>
        <source>Email</source>
        <translation>电子邮件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyImportDetailDialog.cpp" line="221"/>
        <source>Status</source>
        <translation>状态</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyImportDetailDialog.cpp" line="222"/>
        <source>Fingerprint</source>
        <translation>指纹</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyImportDetailDialog.cpp" line="266"/>
        <source>Private</source>
        <translation>私钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyImportDetailDialog.cpp" line="269"/>
        <source>Public</source>
        <translation>公钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyImportDetailDialog.cpp" line="170"/>
        <location filename="../../../../src/ui/dialog/import_export/KeyImportDetailDialog.cpp" line="272"/>
        <source>Unchanged</source>
        <translation>未变化</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyImportDetailDialog.cpp" line="110"/>
        <source>Import Completed with Issues</source>
        <translation>导入完成，但存在一些问题</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyImportDetailDialog.cpp" line="111"/>
        <source>%1 of %2 key(s) could not be imported.</source>
        <translation>无法导入 %1 个密钥，共 %2 个。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyImportDetailDialog.cpp" line="116"/>
        <source>Import Successful</source>
        <translation>导入成功</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyImportDetailDialog.cpp" line="118"/>
        <source>Successfully processed %1 key(s).</source>
        <translation>成功处理 %1 个密钥。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyImportDetailDialog.cpp" line="120"/>
        <source>Nothing to Import</source>
        <translation>无需导入</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyImportDetailDialog.cpp" line="122"/>
        <source>All %1 key(s) are already up to date.</source>
        <translation>所有 %1 个密钥已是最新状态。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyImportDetailDialog.cpp" line="150"/>
        <source>Summary</source>
        <translation>摘要</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyImportDetailDialog.cpp" line="172"/>
        <source>Private Keys Read</source>
        <translation>已读取私钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyImportDetailDialog.cpp" line="173"/>
        <source>Private Keys Imported</source>
        <translation>已导入私钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyImportDetailDialog.cpp" line="174"/>
        <source>Private Keys Unchanged</source>
        <translation>未更改的私钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyImportDetailDialog.cpp" line="275"/>
        <source>New Key</source>
        <translation>新密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyImportDetailDialog.cpp" line="278"/>
        <source>New Subkey</source>
        <translation>新子密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyImportDetailDialog.cpp" line="282"/>
        <source>New Signature</source>
        <translation>新签名</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyImportDetailDialog.cpp" line="286"/>
        <source>New UID</source>
        <translation>新 UID</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyImportDetailDialog.cpp" line="149"/>
        <source>%1 of %2 key(s) carried more signatures than are checked; those past the limit were not imported.</source>
        <translation>%2 个密钥中有 %1 个携带的签名数超过了检查上限；超出限制的签名未导入。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyImportDetailDialog.cpp" line="231"/>
        <source>Signature Check Limit Reached</source>
        <translation>已达到签名检查上限</translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/dialog/import_export/KeyImportDetailDialog.cpp" line="180"/>
        <source>%1 of %n key(s) could not be imported.</source>
        <translation>
            <numerusform>无法导入 %n 个密钥中的 %1 个。</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/dialog/import_export/KeyImportDetailDialog.cpp" line="185"/>
        <source>%1 of %n key(s) carried more signatures than are checked; those past the limit were not imported.</source>
        <translation>
            <numerusform>%n 个密钥中有 %1 个携带的签名数超过了检查上限；超出限制的签名未导入。</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/dialog/import_export/KeyImportDetailDialog.cpp" line="192"/>
        <source>Successfully processed %n key(s).</source>
        <translation>
            <numerusform>成功处理 %n 个密钥。</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/dialog/import_export/KeyImportDetailDialog.cpp" line="195"/>
        <source>All %n key(s) are already up to date.</source>
        <translation>
            <numerusform>所有 %n 个密钥已是最新状态。</numerusform>
        </translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::KeyList</name>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="671"/>
        <source>Refresh</source>
        <translation>刷新</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="673"/>
        <source>Refresh the key list to synchronize changes.</source>
        <translation>刷新密钥列表以同步更改。</translation>
    </message>
    <message>
        <source>Sync Public Key</source>
        <translation type="vanished">同步公钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="835"/>
        <source>Key ID</source>
        <translation>密钥 ID</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="837"/>
        <source>Algorithm</source>
        <translation>算法</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="843"/>
        <source>Owner Trust</source>
        <translation>所有者信任</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="839"/>
        <source>Create Date</source>
        <translation>创建时间</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="847"/>
        <source>Comment</source>
        <translation>注释</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="687"/>
        <source>New Key Group</source>
        <translation>新建密钥组</translation>
    </message>
    <message>
        <source>Key Databases</source>
        <translation type="vanished">密钥数据库</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="1643"/>
        <source>Refreshing Key List...</source>
        <translation>正在刷新密钥列表...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="1700"/>
        <source>Import Keys</source>
        <translation>导入密钥</translation>
    </message>
    <message>
        <source>Sync public keys with the default keyserver.</source>
        <translation type="vanished">与默认密钥服务器同步公钥。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="400"/>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="1513"/>
        <source>New Category...</source>
        <translation>新建分类...</translation>
    </message>
    <message>
        <source>Sync public keys with the key server configured as the default.</source>
        <translation type="vanished">与默认密钥服务器同步公钥。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="675"/>
        <source>Uncheck All</source>
        <translation>取消全选</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="676"/>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="1015"/>
        <source>Uncheck all keys in the current tab.</source>
        <translation>取消选中当前标签页中的所有密钥。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="678"/>
        <source>Check All</source>
        <translation>全选</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="679"/>
        <source>Check all keys in the current tab.</source>
        <translation>选中当前标签页中的所有密钥。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="682"/>
        <source>Search keys by user ID, key ID, fingerprint...</source>
        <translation>通过用户 ID、密钥 ID、指纹等搜索密钥...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="684"/>
        <source>Columns</source>
        <translation>列</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="685"/>
        <source>Choose visible key table columns.</source>
        <translation>选择可见的密钥表格列。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="689"/>
        <source>Create a key group from checked encryption-capable keys.</source>
        <translation>从选中的可用于加密的密钥创建一个密钥组。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="802"/>
        <source>Switch between key databases.</source>
        <translation>在密钥数据库之间切换。</translation>
    </message>
    <message>
        <source>Channel %1</source>
        <translation type="vanished">通道 %1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="783"/>
        <source>No key database available</source>
        <translation>没有可用的密钥数据库</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="792"/>
        <source>Key Database</source>
        <translation>密钥数据库</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="803"/>
        <source>Click to switch key databases.</source>
        <translation>点击以在密钥数据库之间切换。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="841"/>
        <source>Expire Date</source>
        <translation>到期日期</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="845"/>
        <source>Subkeys</source>
        <translation>子密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="849"/>
        <source>Status</source>
        <translation>状态</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="853"/>
        <source>No optional columns</source>
        <translation>没有可选列</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="858"/>
        <source>Reset Column Widths</source>
        <translation>重置列宽</translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="1017"/>
        <source>%n key(s) checked</source>
        <translation>
            <numerusform>%n 个密钥已选中</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="1025"/>
        <source>%n of them are not shown by the current category or search filter.</source>
        <translation>
            <numerusform>其中%n个未被当前类别或搜索筛选器显示。</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="1130"/>
        <source>The key database &quot;%1&quot; is no longer available; showing the default one.</source>
        <translation>密钥数据库 &quot;%1&quot; 已不可用，正在显示默认数据库。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="1441"/>
        <source>Delete Category</source>
        <translation>删除分类</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="1442"/>
        <source>Delete category &quot;%1&quot;? This removes the grouping only; the keys themselves are not affected.</source>
        <translation>删除类别 &quot;%1&quot;? 此操作仅移除分组，密钥本身不受影响。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="1519"/>
        <source>Set Colour...</source>
        <translation>设置颜色...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="1523"/>
        <source>Reset Colour</source>
        <translation>重置颜色</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="1534"/>
        <source>Edit Category...</source>
        <translation>编辑类别...</translation>
    </message>
    <message>
        <source>Rename Category...</source>
        <translation type="vanished">重命名类别...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="1538"/>
        <source>Delete Category...</source>
        <translation>删除分类...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="1555"/>
        <source>Choose Category Colour</source>
        <translation>选择分类颜色</translation>
    </message>
    <message>
        <source>New Category</source>
        <translation type="vanished">新建分类</translation>
    </message>
    <message>
        <source>Category name:</source>
        <translation type="vanished">分类名称：</translation>
    </message>
    <message>
        <source>Category Colour (optional)</source>
        <translation type="vanished">分类颜色（可选）</translation>
    </message>
    <message>
        <source>Rename Category</source>
        <translation type="vanished">重命名分类</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="1648"/>
        <source>Key List Refreshed.</source>
        <translation>密钥列表已刷新。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="1702"/>
        <source>You&apos;ve dropped something on the key list.
GpgFrontend will now try to import key(s).</source>
        <translation>您在密钥列表上放置了某些内容。
GpgFrontend 现在将尝试导入密钥。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="1707"/>
        <source>Ask before importing keys next time.</source>
        <translation>下次导入密钥前询问。</translation>
    </message>
    <message>
        <source>The key has been updated</source>
        <translation type="vanished">密钥已更新</translation>
    </message>
    <message>
        <source>No need to update the key</source>
        <translation type="vanished">无需更新密钥</translation>
    </message>
    <message>
        <source>Syncing Key List...</source>
        <translation type="vanished">正在同步密钥列表...</translation>
    </message>
    <message>
        <source>Sync [%1/%2] %3 %4</source>
        <translation type="vanished">同步 [%1/%2] %3 %4</translation>
    </message>
    <message>
        <source>Key List Sync Done.</source>
        <translation type="vanished">密钥列表同步完成。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="1836"/>
        <source>No key matches &quot;%1&quot;</source>
        <translation>没有密钥匹配&quot;%1&quot;</translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="1837"/>
        <source>%n key(s) match &quot;%1&quot;</source>
        <translation>
            <numerusform>有 %n 个密钥匹配&quot;%1&quot;</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="86"/>
        <source>Default: used when an operation does not explicitly select a key database.</source>
        <translation>默认：当操作未明确选择密钥数据库时使用。</translation>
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
        <translation>密钥组</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="98"/>
        <source>Only Public Key</source>
        <translation>只有公钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="106"/>
        <source>Has Private Key</source>
        <translation>有私钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="114"/>
        <source>Expiring Soon</source>
        <translation>即将过期</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="120"/>
        <source>No Primary Key</source>
        <translation>无主密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="130"/>
        <source>Revoked</source>
        <translation>已吊销</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="137"/>
        <source>Expired</source>
        <translation>已到期</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="144"/>
        <source>Disabled</source>
        <translation>已禁用</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="193"/>
        <source>KeyPair Management</source>
        <translation>密钥对管理</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="250"/>
        <source>Copy</source>
        <translation>复制</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="260"/>
        <source>Export</source>
        <translation>导出</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="268"/>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="727"/>
        <source>Key Operations</source>
        <translation>密钥操作</translation>
    </message>
    <message>
        <source>Keyserver</source>
        <translation type="vanished">密钥服务器</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="277"/>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1411"/>
        <source>Category</source>
        <translation>类别</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="333"/>
        <source>Open</source>
        <translation>打开</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="333"/>
        <source>Open Key File</source>
        <translation>打开密钥文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="339"/>
        <source>Close</source>
        <translation>关闭</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="344"/>
        <source>New Keypair</source>
        <translation>新密钥对</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="345"/>
        <source>Generate KeyPair</source>
        <translation>生成密钥对</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="352"/>
        <source>Quick Generate</source>
        <translation>快速生成</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="353"/>
        <source>Generate a key pair in one click, with the default profile and user ID pattern from Settings</source>
        <translation>一键生成密钥对，使用设置中的默认配置文件和用户 ID 模式</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="362"/>
        <source>New Subkey</source>
        <translation>新子密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="363"/>
        <source>Generate Subkey For Selected KeyPair</source>
        <translation>为选定的密钥对生成子密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="372"/>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="611"/>
        <source>File</source>
        <translation>文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="373"/>
        <source>Import New Key From File</source>
        <translation>从文件导入新密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="379"/>
        <source>Clipboard</source>
        <translation>剪贴板</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="380"/>
        <source>Import New Key From Clipboard</source>
        <translation>从剪贴板导入新密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="388"/>
        <source>Key Package</source>
        <translation>密钥包</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="389"/>
        <source>Import Key(s) From a Key Package</source>
        <translation>从密钥包导入密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="394"/>
        <source>Export To Clipboard</source>
        <translation>导出到剪贴板</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="395"/>
        <source>Export Checked Key(s) To Clipboard</source>
        <translation>将选中的密钥导出到剪贴板</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="400"/>
        <source>Export As Key Package</source>
        <translation>导出为密钥包</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="401"/>
        <source>Export Checked Key(s) To a Key Package</source>
        <translation>将勾选的密钥导出到密钥包</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="406"/>
        <source>Export As OpenSSH</source>
        <translation>导出为 OpenSSH</translation>
    </message>
    <message>
        <source>Export Checked Key As OpenSSH Format to File</source>
        <translation type="vanished">将选中的密钥导出为 OpenSSH 格式文件</translation>
    </message>
    <message>
        <source>Delete Selected Key(s)</source>
        <translation type="vanished">删除这些选定的密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="416"/>
        <source>Delete the Selected keys</source>
        <translation>删除选定的密钥</translation>
    </message>
    <message>
        <source>Delete Checked Key(s)</source>
        <translation type="vanished">删除选中的密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="407"/>
        <source>Export a single key in OpenSSH format to a file</source>
        <translation>将单个密钥以 OpenSSH 格式导出到文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="415"/>
        <source>Delete Selected Keys</source>
        <translation>删除选中的密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="422"/>
        <source>Refresh Key List</source>
        <translation>刷新密钥列表</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="423"/>
        <source>Re-read the keyring from disk</source>
        <translation>从磁盘重新读取密钥环</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="431"/>
        <source>Find Key</source>
        <translation>查找密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="431"/>
        <source>Jump to the search box</source>
        <translation>跳转到搜索框</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="438"/>
        <source>Delete Checked Keys</source>
        <translation>删除已勾选的密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="439"/>
        <source>Delete the Checked keys</source>
        <translation>删除选中的密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="444"/>
        <source>Show Key Details</source>
        <translation>显示密钥详情</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="445"/>
        <source>Show Details for this Key</source>
        <translation>显示此密钥的详细信息</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="450"/>
        <source>Set Owner Trust Level</source>
        <translation>设置所有者信任级别</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="451"/>
        <source>Set how much you trust this key to certify others</source>
        <translation>设置您信任此密钥认证他人的程度</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="492"/>
        <source>Copy Fingerprint</source>
        <translation>复制指纹</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="493"/>
        <source>Copy this key&apos;s full fingerprint to the clipboard</source>
        <translation>将此密钥的完整指纹复制到剪贴板</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="497"/>
        <source>Fingerprint</source>
        <translation>指纹</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="500"/>
        <source>Copy Key ID</source>
        <translation>复制密钥 ID</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="501"/>
        <source>Copy this key&apos;s ID to the clipboard</source>
        <translation>将此密钥的 ID 复制到剪贴板</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="505"/>
        <source>Key ID</source>
        <translation>密钥 ID</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="509"/>
        <source>Copy Email</source>
        <translation>复制电子邮件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="510"/>
        <source>Copy this key&apos;s email address to the clipboard</source>
        <translation>将此密钥的电子邮件地址复制到剪贴板</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="514"/>
        <source>Email</source>
        <translation>电子邮件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="518"/>
        <source>Copy Public Key Block</source>
        <translation>复制公钥块</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="519"/>
        <source>Copy this key&apos;s armored public key block to the clipboard, ready to paste or send</source>
        <translation>复制此密钥的 ASCII 装甲公钥块到剪贴板，以便粘贴或发送</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="529"/>
        <source>Certify Key...</source>
        <translation>认证密钥...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="530"/>
        <source>Sign this key&apos;s identity with your key</source>
        <translation>使用您的密钥签名此密钥的身份</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="541"/>
        <source>Set Expiry...</source>
        <translation>设置过期时间...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="541"/>
        <source>Change when this key expires</source>
        <translation>更改此密钥的过期时间</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="553"/>
        <source>Export Public Key...</source>
        <translation>导出公钥...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="554"/>
        <source>Save this key&apos;s public half to a file you can send</source>
        <translation>将此密钥的公钥部分保存到文件，以便发送</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="563"/>
        <source>Export Private Key...</source>
        <translation>导出私钥...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="564"/>
        <source>Save this key&apos;s private half to a file — keep it to yourself</source>
        <translation>将此密钥的私钥部分保存到文件—请自行妥善保管</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="573"/>
        <source>Generate Revocation Certificate...</source>
        <translation>生成吊销证书...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="574"/>
        <source>Create a certificate that can revoke this key, to store somewhere safe in case you ever lose control of it</source>
        <translation>创建一个可吊销此密钥的证书，并将其存储在安全的地方，以防您失去对密钥的控制</translation>
    </message>
    <message>
        <source>Search Keyserver...</source>
        <translation type="vanished">搜索密钥服务器...</translation>
    </message>
    <message>
        <source>Search a keyserver and import keys</source>
        <translation type="vanished">搜索密钥服务器并导入密钥</translation>
    </message>
    <message>
        <source>Publish Key to Keyserver...</source>
        <translation type="vanished">将密钥发布到密钥服务器...</translation>
    </message>
    <message>
        <source>Refresh Selected from Keyserver</source>
        <translation type="vanished">从密钥服务器刷新选中的密钥</translation>
    </message>
    <message>
        <source>Fetch the latest copy of these key(s) from the key server, picking up new signatures and revocations</source>
        <translation type="vanished">从密钥服务器获取这些密钥的最新副本，以获取新签名和吊销信息</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="586"/>
        <source>Set Owner Trust for Checked Keys...</source>
        <translation>为选中的密钥设置所有者信任...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="587"/>
        <source>Give every checked key the same owner trust level</source>
        <translation>为每个选中的密钥设置相同的所有者信任级别</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="592"/>
        <source>Extend Expiry of Checked Keys...</source>
        <translation>延长选中密钥的过期时间...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="593"/>
        <source>Push back the expiry date of every checked private key in one step</source>
        <translation>一步将所有选中的私钥的过期日期延后</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="599"/>
        <source>Back Up All Private Keys...</source>
        <translation>备份所有私钥...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="600"/>
        <source>Export every private key in this keyring to a single key package</source>
        <translation>将此密钥环中的所有私钥导出到一个密钥包中</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="615"/>
        <source>Edit</source>
        <translation>编辑</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="624"/>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="683"/>
        <source>Key</source>
        <translation>密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="625"/>
        <source>Generate Key</source>
        <translation>生成密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="630"/>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="706"/>
        <source>Import Key</source>
        <translation>导入密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="637"/>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="713"/>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="714"/>
        <source>Export Key</source>
        <translation>导出密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="653"/>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="740"/>
        <source>Delete</source>
        <translation>删除</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="658"/>
        <source>Operations</source>
        <translation>操作</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="669"/>
        <source>Bulk</source>
        <translation>批量</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="707"/>
        <source>Import key</source>
        <translation>导入密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="728"/>
        <source>Certify, set expiry, add a subkey, set trust, revoke</source>
        <translation>认证、设置有效期、添加子密钥、设置信任、吊销</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="741"/>
        <source>Delete the selected or the checked keys</source>
        <translation>删除已选择或已勾选的密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="747"/>
        <source>View</source>
        <translation>查看</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="861"/>
        <source>Deleting Keys</source>
        <translation>删除密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="862"/>
        <source>Are you sure that you want to delete the following keys?</source>
        <translation>您确定要删除以下密钥吗？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="864"/>
        <source>The action can not be undone.</source>
        <translation>该操作无法撤消。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="921"/>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="933"/>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1139"/>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1150"/>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1163"/>
        <source>Error</source>
        <translation>错误</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="950"/>
        <source>%1 is empty</source>
        <translation>%1 为空</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="954"/>
        <source>%1 copied to clipboard</source>
        <translation>%1 已复制到剪贴板</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1009"/>
        <source>Nothing to Extend</source>
        <translation>没有可延期的密钥</translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1010"/>
        <source>None of the %n selected key(s) has a private key, so their expiry cannot be changed. Expiry is set on keys you own.</source>
        <translation>
            <numerusform>所选的 %n 个密钥均没有私钥，因此无法更改其过期时间。过期时间仅在您拥有的密钥上设置。</numerusform>
        </translation>
    </message>
    <message>
        <source>Please check or select a key before doing this operation.</source>
        <translation type="vanished">请先勾选或选择一个密钥再执行此操作。</translation>
    </message>
    <message>
        <source>Publish Key to Keyserver</source>
        <translation type="vanished">发布密钥到密钥服务器</translation>
    </message>
    <message>
        <source>You are about to upload the following public key(s) to the default keyserver:</source>
        <translation type="vanished">您即将将以下公钥上传到默认密钥服务器：</translation>
    </message>
    <message>
        <source>Publication is &lt;b&gt;permanent and public&lt;/b&gt;: the key(s) cannot be removed from most keyservers once uploaded. Only the public part is uploaded, never your private key.</source>
        <translation type="vanished">发布是&lt;b&gt;永久且公开的&lt;/b&gt;：密钥一旦上传，无法从大多数密钥服务器中移除。仅上传公钥部分，绝不会上传您的私钥。</translation>
    </message>
    <message>
        <source>Do you want to proceed?</source>
        <translation type="vanished">是否继续？</translation>
    </message>
    <message>
        <source>Upload Failed</source>
        <translation type="vanished">上传失败</translation>
    </message>
    <message>
        <source>The public key was uploaded to the key server.</source>
        <translation type="vanished">公钥已上传到密钥服务器。</translation>
    </message>
    <message>
        <source>The public key was uploaded to %1.</source>
        <translation type="vanished">公钥已上传到 %1。</translation>
    </message>
    <message>
        <source>Fingerprint: %1</source>
        <translation type="vanished">指纹：%1</translation>
    </message>
    <message>
        <source>Upload Complete</source>
        <translation type="vanished">上传完成</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="962"/>
        <source>Undefined</source>
        <translation>未定义</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="962"/>
        <source>Never</source>
        <translation>从不</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="962"/>
        <source>Marginal</source>
        <translation>边际</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="962"/>
        <source>Full</source>
        <translation>完全</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="963"/>
        <source>Ultimate</source>
        <translation>终极</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="967"/>
        <source>Modify Owner Trust Level</source>
        <translation>修改所有者信任级别</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="968"/>
        <source>Trust level to apply to %1 checked key(s):</source>
        <translation>要应用于 %1 个已选密钥的信任级别：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="987"/>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1062"/>
        <source>Partially Failed</source>
        <translation>部分失败</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="988"/>
        <source>Failed to set owner trust on %1 key(s).</source>
        <translation>设置 %1 个密钥的所有者信任失败。</translation>
    </message>
    <message>
        <source>Please check some private keys before doing this operation.</source>
        <translation type="vanished">请先选择一些私钥再执行此操作。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1017"/>
        <source>Extend Expiry of Checked Keys</source>
        <translation>延长已选密钥的过期时间</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1020"/>
        <source>New expiry date to apply to %1 private key(s):</source>
        <translation>要应用于 %1 个私钥的新过期日期：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1028"/>
        <source>Never expires</source>
        <translation>永不过期</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1047"/>
        <source>Extending Expiry</source>
        <translation>正在延长过期时间</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1063"/>
        <source>Failed to update expiry on %1 key(s).</source>
        <translation>更新 %1 个密钥的过期时间失败。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1081"/>
        <source>No Private Keys</source>
        <translation>没有私钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1082"/>
        <source>There are no private keys in this keyring to back up.</source>
        <translation>此密钥环中没有要备份的私钥。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1095"/>
        <source>private key(s) backed up</source>
        <translation>已备份的私钥</translation>
    </message>
    <message>
        <source>Enter PIN</source>
        <translation type="vanished">输入PIN</translation>
    </message>
    <message>
        <source>Please enter PIN to decrypt the Key:</source>
        <translation type="vanished">请输入 PIN 来解密密钥：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1410"/>
        <source>Category (%1 keys)</source>
        <translation>类别 (%1 个密钥)</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1422"/>
        <source>Remove From This Category</source>
        <translation>从此类别中移除</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1458"/>
        <source>New Category...</source>
        <translation>新建类别...</translation>
    </message>
    <message>
        <source>New Category</source>
        <translation type="vanished">新建类别</translation>
    </message>
    <message>
        <source>Category name:</source>
        <translation type="vanished">类别名称：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1489"/>
        <source>%1 keys · %2 private · %3 expiring soon · %4 expired or revoked</source>
        <translation>%1 密钥 · %2 私钥 · %3 即将过期 · %4 已过期或已吊销</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1496"/>
        <source>%1 key(s) expire within %2 days. See the &quot;Expiring Soon&quot; tab.</source>
        <translation>%1 个密钥将在 %2 天内过期。请参阅“即将过期”选项卡。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1500"/>
        <source>No key expires within the next %1 days.</source>
        <translation>未来 %1 天内没有密钥过期。</translation>
    </message>
    <message>
        <source>Forbidden</source>
        <translation type="vanished">禁止</translation>
    </message>
    <message>
        <source>Upload the checked public key(s) to the key server configured as the default</source>
        <translation type="vanished">将勾选的公钥上传到配置为默认的密钥服务器</translation>
    </message>
    <message>
        <source>Please check some keys before doing this operation.</source>
        <translation type="vanished">请在执行此操作之前勾选一些密钥。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="895"/>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1178"/>
        <source>key(s) exported</source>
        <translation>导出的密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="911"/>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1129"/>
        <source>Exporting</source>
        <translation>导出中</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="922"/>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="934"/>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1140"/>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1151"/>
        <source>Unknown error occurred</source>
        <translation>发生了未知错误</translation>
    </message>
    <message>
        <source>The public key was uploaded to the key server.

Fingerprint: %1</source>
        <translation type="vanished">公钥已上传至密钥服务器。

指纹：%1</translation>
    </message>
    <message>
        <source>The public key was uploaded to %1.

Fingerprint: %2</source>
        <translation type="vanished">公钥已上传至 %1。

指纹：%2</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1110"/>
        <source>Invalid Operation</source>
        <translation>无效操作</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1111"/>
        <source>If a key pair does not have a private key then it will not be able to generate sub-keys.</source>
        <translation>如果密钥对没有私钥，那么它将无法生成子密钥。</translation>
    </message>
    <message>
        <source>Please check a key before performing this operation.</source>
        <translation type="vanished">请在执行此操作前勾选一个密钥。</translation>
    </message>
    <message>
        <source>This operation accepts just a single key.</source>
        <translation type="vanished">此操作只接受单个密钥。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1164"/>
        <source>This key may not be able to export as OpenSSH format. Please check the key-size of the subkey(s) used to sign.</source>
        <translation>此密钥可能无法导出为 OpenSSH 格式。请检查用于签名的子密钥的密钥大小。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1173"/>
        <source>Export OpenSSH Key To File</source>
        <translation>将 OpenSSH 密钥导出到文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1174"/>
        <source>OpenSSH Public Key Files</source>
        <translation>OpenSSH 公钥文件</translation>
    </message>
    <message>
        <source>Import Key Package</source>
        <translation type="vanished">导入密钥包</translation>
    </message>
    <message>
        <source>Cannot open this file. Please make sure that this is a regular file and it&apos;s readable.</source>
        <translation type="vanished">无法打开此文件。请确保这是一个普通文件，并且有读取权限。</translation>
    </message>
    <message>
        <source>The target file is too large for a key package.</source>
        <translation type="vanished">目标文件对于密钥包来说太大。</translation>
    </message>
    <message>
        <source>Import Key Package Passphrase File</source>
        <translation type="vanished">导入密钥包口令文件</translation>
    </message>
    <message>
        <source>Key Package Passphrase File</source>
        <translation type="vanished">密钥包口令文件</translation>
    </message>
    <message>
        <source>The target file is too large for a key package passphrase.</source>
        <translation type="vanished">目标文件对于密钥包口令来说太大。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1196"/>
        <source>key(s) imported</source>
        <translation>已导入密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1003"/>
        <source>Not every selected key could be deleted. The key list shows the ones that are still there.</source>
        <translation>并非所有已选密钥都能删除。密钥列表显示了仍然存在的密钥。</translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1156"/>
        <source>New expiry date to apply to %n private key(s):</source>
        <translation>
            <numerusform>要应用于 %n 个私钥的新过期日期：</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1200"/>
        <source>Failed to update expiry on %n key(s).</source>
        <translation>
            <numerusform>更新 %n 个密钥的过期时间失败。</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1315"/>
        <source>All Files</source>
        <translation>所有文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1322"/>
        <source>Export Error</source>
        <translation>导出错误</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1323"/>
        <source>Couldn&apos;t open %1 for writing</source>
        <translation>无法打开 %1 进行写入</translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1545"/>
        <source>Category (%n keys)</source>
        <translation>
            <numerusform>类别 (%n 个密钥)</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1649"/>
        <source>%n key(s) expire within %1 days. See the &quot;Expiring Soon&quot; tab.</source>
        <translation>
            <numerusform>%n 个密钥将在 %1 天内过期。请参阅“即将过期”选项卡。</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1103"/>
        <source>Trust level to apply to %n checked key(s):</source>
        <translation>
            <numerusform>要应用于 %n 个已选密钥的信任级别：</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1123"/>
        <source>Failed to set owner trust on %n key(s).</source>
        <translation>
            <numerusform>设置 %n 个密钥的所有者信任失败。</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/KeyMgmt.cpp" line="1115"/>
        <source>Modifying Owner Trust</source>
        <translation>修改所有者信任</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::KeyNewUIDDialog</name>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyNewUIDDialog.cpp" line="52"/>
        <source>Add a new User ID</source>
        <translation>添加新的用户 ID</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyNewUIDDialog.cpp" line="59"/>
        <source>A User ID pairs a name with an optional email and comment. The name is required.</source>
        <translation>用户 ID 将名称与可选的电子邮件和注释配对。名称为必填项。</translation>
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
        <translation>可选注释</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyNewUIDDialog.cpp" line="77"/>
        <source>Name</source>
        <translation>名称</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyNewUIDDialog.cpp" line="78"/>
        <source>Email</source>
        <translation>电子邮件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyNewUIDDialog.cpp" line="79"/>
        <source>Comment</source>
        <translation>注释</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyNewUIDDialog.cpp" line="86"/>
        <source>Create</source>
        <translation>创建</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyNewUIDDialog.cpp" line="97"/>
        <source>The new User ID will be set as the primary User ID.</source>
        <translation>新的用户 ID 将被设置为主要用户 ID。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyNewUIDDialog.cpp" line="146"/>
        <source>Enter a name for the User ID.</source>
        <translation>为用户 ID 输入一个名称。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyNewUIDDialog.cpp" line="159"/>
        <source>Please give a valid email address.</source>
        <translation>请提供有效的电子邮件地址。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyNewUIDDialog.cpp" line="161"/>
        <source>Ready to create the User ID.</source>
        <translation>准备创建用户 ID。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyNewUIDDialog.cpp" line="203"/>
        <source>Successful Operation</source>
        <translation>操作成功</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyNewUIDDialog.cpp" line="204"/>
        <source>Successfully added a new UID.</source>
        <translation>成功添加新的 UID。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyNewUIDDialog.cpp" line="212"/>
        <source>Operation Failed</source>
        <translation>操作失败</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyNewUIDDialog.cpp" line="213"/>
        <source>An error occurred during the operation.</source>
        <translation>操作过程中发生错误。</translation>
    </message>
    <message>
        <source>Notice: The New UID Created will be set as Primary.</source>
        <translation type="vanished">注意：创建的新 UID 将设置为主要。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyNewUIDDialog.cpp" line="123"/>
        <source>Create New UID</source>
        <translation>创建新的 UID</translation>
    </message>
    <message>
        <source>Name must contain at least five characters.</source>
        <translation type="vanished">名称必须至少包含五个字符。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyNewUIDDialog.cpp" line="153"/>
        <source>Name and comment must not contain the characters &apos;(&apos;, &apos;)&apos;, &apos;&lt;&apos;, &apos;&gt;&apos; or control characters.</source>
        <translation>名称和注释不得包含字符 &apos;(&apos;, &apos;)&apos;, &apos;&lt;&apos;, &apos;&gt;&apos; 或控制字符。</translation>
    </message>
    <message>
        <source>Please give a email address.</source>
        <translation type="vanished">请提供一个电子邮件地址。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyNewUIDDialog.cpp" line="217"/>
        <source>Creating UID</source>
        <translation>正在创建 UID</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::KeyPairDetailTab</name>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairDetailTab.cpp" line="74"/>
        <source>Owner</source>
        <translation>所有者</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairDetailTab.cpp" line="75"/>
        <source>Primary Key</source>
        <translation>主密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairDetailTab.cpp" line="76"/>
        <source>Fingerprint</source>
        <translation>指纹</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairDetailTab.cpp" line="77"/>
        <source>Additional UIDs</source>
        <translation>额外的 UID</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairDetailTab.cpp" line="116"/>
        <source>Name</source>
        <translation>名称</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairDetailTab.cpp" line="117"/>
        <source>Email Address</source>
        <translation>电子邮件地址</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairDetailTab.cpp" line="118"/>
        <source>Comment</source>
        <translation>注释</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairDetailTab.cpp" line="131"/>
        <source>Key ID</source>
        <translation>密钥 ID</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairDetailTab.cpp" line="135"/>
        <source>Algorithm</source>
        <translation>算法</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairDetailTab.cpp" line="139"/>
        <source>Algorithm Detail</source>
        <translation>算法详情</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairDetailTab.cpp" line="144"/>
        <source>Key Format Version</source>
        <translation>密钥格式版本</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairDetailTab.cpp" line="152"/>
        <source>Key Size</source>
        <translation>密钥大小</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairDetailTab.cpp" line="156"/>
        <source>Usage</source>
        <translation>用法</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairDetailTab.cpp" line="161"/>
        <source>Owner Trust Level</source>
        <translation>所有者信任级别</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairDetailTab.cpp" line="169"/>
        <source>Create Date (Local Time)</source>
        <translation>创建时间（本地时间）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairDetailTab.cpp" line="175"/>
        <source>Expires on (Local Time)</source>
        <translation>到期时间（本地时间）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairDetailTab.cpp" line="183"/>
        <source>Last Update (Local Time)</source>
        <translation>上次更新（本地时间）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairDetailTab.cpp" line="188"/>
        <source>Primary Key Existence</source>
        <translation>主密钥存在</translation>
    </message>
    <message>
        <source>Notice: The public key has been published on the key server.</source>
        <translation type="vanished">注意：公钥已发布到密钥服务器。</translation>
    </message>
    <message>
        <source>Notice: The public key has been published on %1.</source>
        <translation type="vanished">注意：公钥已发布到 %1。</translation>
    </message>
    <message>
        <source>Copy</source>
        <translation type="vanished">复制</translation>
    </message>
    <message>
        <source>copy fingerprint to clipboard</source>
        <translation type="vanished">将指纹复制到剪贴板</translation>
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
        <translation>证书</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairDetailTab.cpp" line="270"/>
        <source>Encrypt</source>
        <translation>加密</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairDetailTab.cpp" line="271"/>
        <source>Sign</source>
        <translation>签名</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairDetailTab.cpp" line="272"/>
        <source>Auth</source>
        <translation>认证</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairDetailTab.cpp" line="298"/>
        <source>Never Expire</source>
        <translation>永不过期</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairDetailTab.cpp" line="317"/>
        <source>No Data</source>
        <translation>没有数据</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairDetailTab.cpp" line="332"/>
        <source>Warning: The primary key has expired.</source>
        <translation>警告：主密钥已过期。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairDetailTab.cpp" line="335"/>
        <source>Warning: The primary key has been revoked.</source>
        <translation>警告：主密钥已被吊销。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairDetailTab.cpp" line="338"/>
        <source>Warning: The primary key is not exists.</source>
        <translation>警告：主密钥不存在。</translation>
    </message>
    <message>
        <source>Notice: The public key has been published on keys.openpgp.org.</source>
        <translation type="vanished">提示：公钥已在 keys.openpgp.org 上公布。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairDetailTab.cpp" line="338"/>
        <source>This key has been revoked and must not be used any more.</source>
        <translation>此密钥已被吊销，不得再使用。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairDetailTab.cpp" line="342"/>
        <source>This key has expired.</source>
        <translation>此密钥已过期。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairDetailTab.cpp" line="347"/>
        <source>The primary key&apos;s secret is not on this device. The subkeys can still sign and decrypt, but this key cannot certify or be changed.</source>
        <translation>主密钥的私钥不在本设备上。子密钥仍可签名和解密，但此密钥无法进行认证或更改。</translation>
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
        <translation>导出公钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairOperaTab.cpp" line="87"/>
        <source>Export Private Key</source>
        <translation>导出私钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairOperaTab.cpp" line="98"/>
        <source>Modify Expiration Datetime (Primary Key)</source>
        <translation>修改到期时间（主密钥）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairOperaTab.cpp" line="105"/>
        <source>Modify Password</source>
        <translation>修改密码</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairOperaTab.cpp" line="177"/>
        <source>Generate Revoke Certificate</source>
        <translation>生成吊销证书</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairOperaTab.cpp" line="114"/>
        <source>Revoke Certificate Operation</source>
        <translation>吊销证书操作</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairOperaTab.cpp" line="125"/>
        <source>Set Owner Trust Level</source>
        <translation>设置所有者信任级别</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairOperaTab.cpp" line="161"/>
        <source>Export Full Secret Key</source>
        <translation>导出完整私钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairOperaTab.cpp" line="169"/>
        <source>Export Shortest Secret Key</source>
        <translation>导出最短私钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairOperaTab.cpp" line="182"/>
        <source>Import Revoke Certificate</source>
        <translation>导入吊销证书</translation>
    </message>
    <message>
        <source>Unknown Error</source>
        <translation type="vanished">未知错误</translation>
    </message>
    <message>
        <source>Caught unknown error while exporting the key.</source>
        <translation type="vanished">导出密钥时捕获到未知错误。</translation>
    </message>
    <message>
        <source>Export Key To File</source>
        <translation type="vanished">将密钥导出到文件</translation>
    </message>
    <message>
        <source>Key Files</source>
        <translation type="vanished">密钥文件</translation>
    </message>
    <message>
        <source>Export Error</source>
        <translation type="vanished">导出错误</translation>
    </message>
    <message>
        <source>Couldn&apos;t open %1 for writing</source>
        <translation type="vanished">无法打开 %1 进行写入</translation>
    </message>
    <message>
        <source>Export Successful</source>
        <translation type="vanished">导出成功</translation>
    </message>
    <message>
        <source>The key has been successfully exported to %1.</source>
        <translation type="vanished">密钥已成功导出至 %1。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairOperaTab.cpp" line="247"/>
        <source>Revocation Certificates</source>
        <translation>吊销证书</translation>
    </message>
    <message>
        <source>Generate revocation certificate</source>
        <translation type="vanished">生成吊销证书</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairOperaTab.cpp" line="234"/>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairOperaTab.cpp" line="246"/>
        <source>Import Key Revocation Certificate</source>
        <translation>导入密钥吊销证书</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairOperaTab.cpp" line="235"/>
        <source>You are about to import the</source>
        <translation>您将导入</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairOperaTab.cpp" line="236"/>
        <source>REVOCATION CERTIFICATE</source>
        <translation>吊销证书</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairOperaTab.cpp" line="237"/>
        <source>A successful import will result in the key being irreversibly revoked.</source>
        <translation>导入成功后，密钥将被不可逆转地吊销。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairOperaTab.cpp" line="239"/>
        <source>Do you REALLY want to execute this operation?</source>
        <translation>您真的想执行这个操作吗？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairOperaTab.cpp" line="255"/>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairOperaTab.cpp" line="264"/>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairOperaTab.cpp" line="272"/>
        <source>Error</source>
        <translation>错误</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairOperaTab.cpp" line="256"/>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairOperaTab.cpp" line="273"/>
        <source>Cannot open this file. Please make sure that this is a regular file and it&apos;s readable.</source>
        <translation>无法打开此文件。请确保这是一个普通文件，并且有读取权限。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairOperaTab.cpp" line="265"/>
        <source>The target file is too large for a key revocation certificate.</source>
        <translation>目标文件对于一个密钥吊销证书来说太大了。</translation>
    </message>
    <message>
        <source>WARNING: You are about to export your</source>
        <translation type="vanished">警告: 您将导出您的</translation>
    </message>
    <message>
        <source>PRIVATE KEY</source>
        <translation type="vanished">私钥</translation>
    </message>
    <message>
        <source>This is NOT your Public Key, so &lt;b&gt;DO NOT&lt;/b&gt; share it with anyone.</source>
        <translation type="vanished">这不是公钥，因此&lt;b&gt;切勿&lt;/b&gt;与任何人共享。</translation>
    </message>
    <message>
        <source>You are exporting a &lt;b&gt;minimum size&lt;/b&gt; private key, which removes all signatures except for the latest self-signatures.</source>
        <translation type="vanished">您正在导出一个&lt;b&gt;最小尺寸&lt;/b&gt;的私钥，它会删除除最新自签名外的所有签名。</translation>
    </message>
    <message>
        <source>Do you &lt;b&gt;REALLY&lt;/b&gt; want to proceed?</source>
        <translation type="vanished">您&lt;b&gt;真的&lt;/b&gt;想要继续吗？</translation>
    </message>
    <message>
        <source>Exporting Short Private Key</source>
        <translation type="vanished">导出短私钥</translation>
    </message>
    <message>
        <source>This operation will export your &lt;b&gt;private key&lt;/b&gt;, including both the main key and all subkeys, into an external file. This key is extremely sensitive, and anyone with access to it can impersonate you. DO NOT share this file with anyone!</source>
        <translation type="vanished">此操作会将您的 &lt;b&gt;私钥&lt;/b&gt;（包括主密钥和所有子密钥）导出到一个外部文件中。此密钥极其敏感，任何可以访问它的人都可以冒充你。切勿与任何人共享此文件！</translation>
    </message>
    <message>
        <source>Are you &lt;b&gt;ABSOLUTELY SURE&lt;/b&gt; you want to proceed?</source>
        <translation type="vanished">您是否&lt;b&gt;绝对确定&lt;/b&gt;要继续？</translation>
    </message>
    <message>
        <source>Exporting Private Key</source>
        <translation type="vanished">导出私钥</translation>
    </message>
    <message>
        <source>0 -&gt; No Reason.</source>
        <translation type="vanished">0 -&gt; 无理由。</translation>
    </message>
    <message>
        <source>1 -&gt; This key is no more safe.</source>
        <translation type="vanished">1 -&gt; 密钥不再安全。</translation>
    </message>
    <message>
        <source>2 -&gt; Key is outdated.</source>
        <translation type="vanished">2 -&gt; 密钥已经过时。</translation>
    </message>
    <message>
        <source>3 -&gt; Key is no longer used</source>
        <translation type="vanished">3 -&gt; 密钥不再被使用。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairOperaTab.cpp" line="295"/>
        <source>This file is not a key revocation certificate.</source>
        <translation>此文件不是密钥吊销证书。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairOperaTab.cpp" line="296"/>
        <source>This certificate revokes a different key (%1), not the one shown here.</source>
        <translation>此证书吊销的是另一个密钥（%1），而不是此处显示的密钥。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairOperaTab.cpp" line="308"/>
        <source>The revocation certificate could not be imported, so the key has not been revoked.</source>
        <translation>无法导入吊销证书，因此密钥未被吊销。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairOperaTab.cpp" line="315"/>
        <source>Key Revoked</source>
        <translation>密钥已吊销</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairOperaTab.cpp" line="316"/>
        <source>The key has been revoked.</source>
        <translation>该密钥已被吊销。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::KeyPairPhotosTab</name>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairPhotosTab.cpp" line="56"/>
        <source>Type</source>
        <translation>类型</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairPhotosTab.cpp" line="56"/>
        <source>Flags</source>
        <translation>标志</translation>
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
        <translation>缩略图</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairPhotosTab.cpp" line="106"/>
        <source>List of Photo IDs (%1)</source>
        <translation>头像列表 (%1)</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairPhotosTab.cpp" line="107"/>
        <source>Photo Viewer</source>
        <translation>头像查看器</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::KeyPairSubkeyTab</name>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="181"/>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="310"/>
        <source>Key ID</source>
        <translation>密钥 ID</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="191"/>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="310"/>
        <source>Algorithm</source>
        <translation>算法</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="196"/>
        <source>Algorithm Detail</source>
        <translation>算法详情</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="202"/>
        <source>Key Size</source>
        <translation>密钥大小</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="207"/>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="310"/>
        <source>Usage</source>
        <translation>用法</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="212"/>
        <source>Expires On (Local Time)</source>
        <translation>到期时间（本地时间）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="219"/>
        <source>Create Date (Local Time)</source>
        <translation>创建时间（本地时间）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="223"/>
        <source>Existence</source>
        <translation>存在</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="234"/>
        <source>Key in Smart Card</source>
        <translation>密钥在智能卡中</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="239"/>
        <source>Fingerprint</source>
        <translation>指纹</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="98"/>
        <source>List of the primary key and subkey(s)</source>
        <translation>主密钥和子密钥列表</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="99"/>
        <source>Detail of Selected Primary Key/Subkey</source>
        <translation>选中的主密钥/子密钥详情</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="103"/>
        <source>New Subkey</source>
        <translation>新子密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="106"/>
        <source>Add ADSK(s)</source>
        <translation>添加ADSK</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="186"/>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="310"/>
        <source>Key Type</source>
        <translation>密钥类型</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="229"/>
        <source>Revoked</source>
        <translation>已吊销</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="125"/>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="138"/>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="493"/>
        <source>Export Subkey</source>
        <translation>导出子密钥</translation>
    </message>
    <message>
        <source>Create Date</source>
        <translation type="vanished">创建时间</translation>
    </message>
    <message>
        <source>Expire Date</source>
        <translation type="vanished">到期日期</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="331"/>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="498"/>
        <source>Primary Key</source>
        <translation>主密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="331"/>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="499"/>
        <source>Subkey</source>
        <translation>子密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="332"/>
        <source>ADSK</source>
        <translation>ADSK</translation>
    </message>
    <message>
        <source>Never Expire</source>
        <translation type="vanished">永不过期</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="472"/>
        <source>Never Expires</source>
        <translation>永不过期</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="434"/>
        <source>Exists</source>
        <translation>存在</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="131"/>
        <source>Exporting subkeys is not supported by the current OpenPGP backend.</source>
        <translation>当前的 OpenPGP 后端不支持导出子密钥。</translation>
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
        <translation>导出主密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="511"/>
        <source>Edit Expire Date</source>
        <translation>编辑到期日期</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="515"/>
        <source>Export</source>
        <translation>导出</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="519"/>
        <source>Delete</source>
        <translation>删除</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="523"/>
        <source>Revoke</source>
        <translation>吊销</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="527"/>
        <source>Change Passphrase</source>
        <translation>更改口令</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="531"/>
        <source>Move to Card</source>
        <translation>移至卡片</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="653"/>
        <source>Exporting Subkey</source>
        <translation>正在导出子密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="654"/>
        <source>You are about to export a private subkey.</source>
        <translation>您即将导出一个子密钥的私有部分。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="655"/>
        <source>While subkeys are less critical than the primary key, they should still be handled with care.</source>
        <translation>虽然子密钥没有主密钥那么重要，但仍应小心处理。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="658"/>
        <source>Do you want to proceed with exporting this subkey?</source>
        <translation>是否要继续导出该子密钥？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="685"/>
        <source>Export Key To File</source>
        <translation>将密钥导出到文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="686"/>
        <source>Key Files</source>
        <translation>密钥文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="691"/>
        <source>Export Error</source>
        <translation>导出错误</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="692"/>
        <source>Couldn&apos;t open %1 for writing</source>
        <translation>无法打开 %1 进行写入</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="702"/>
        <source>&lt;h3&gt;You are about to delete the subkey:&lt;/h3&gt;&lt;br /&gt;&lt;b&gt;KeyID:&lt;/b&gt; %1&lt;br /&gt;&lt;br /&gt;This action is irreversible. Please confirm.</source>
        <translation>&lt;h3&gt;您即将删除子密钥：&lt;/h3&gt;&lt;br /&gt;&lt;b&gt;KeyID：&lt;/b&gt; %1&lt;br /&gt;&lt;br /&gt;此操作不可逆。请确认。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="708"/>
        <source>Delete Subkey Confirmation</source>
        <translation>确认删除子密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="723"/>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="808"/>
        <source>Illegal Operation</source>
        <translation>非法的操作</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="724"/>
        <source>Cannot delete the primary key or an invalid subkey.</source>
        <translation>无法删除主密钥或者无效的子密钥。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="732"/>
        <source>Operation Failed</source>
        <translation>操作失败</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="733"/>
        <source>The selected subkey could not be deleted. Please check your permissions or try again.</source>
        <translation>所选子密钥无法删除。请检查权限或重试。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="739"/>
        <source>Operation Successful</source>
        <translation>操作成功</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="740"/>
        <source>The subkey with KeyID %1 has been successfully deleted.</source>
        <translation>密钥ID为 %1 的子密钥已成功删除。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="785"/>
        <source>&lt;h3&gt;Revoke Subkey Confirmation&lt;/h3&gt;&lt;br /&gt;&lt;b&gt;KeyID:&lt;/b&gt; %1&lt;br /&gt;&lt;br /&gt;Revoking a subkey will make it permanently unusable. This action is &lt;b&gt;irreversible&lt;/b&gt;.&lt;br /&gt;Are you sure you want to revoke this subkey?</source>
        <translation>&lt;h3&gt;子密钥吊销确认&lt;/h3&gt;&lt;br /&gt;&lt;b&gt;KeyID:&lt;/b&gt; %1&lt;br /&gt;&lt;br /&gt;吊销子密钥将使其永久不可用。此操作是 &lt;b&gt;不可逆的&lt;/b&gt;。&lt;br /&gt;您确定要吊销此子密钥吗？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="792"/>
        <source>Revoke Subkey</source>
        <translation>吊销子密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="809"/>
        <source>Cannot revoke the primary key or an invalid subkey.</source>
        <translation>无法吊销主密钥或者无效的子密钥。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="814"/>
        <source>0 -&gt; No Reason.</source>
        <translation>0 -&gt; 无理由。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="814"/>
        <source>1 -&gt; This key is no more safe.</source>
        <translation>1 -&gt; 密钥不再安全。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="815"/>
        <source>2 -&gt; Key is outdated.</source>
        <translation>2 -&gt; 密钥已经过时。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="815"/>
        <source>3 -&gt; Key is no longer used</source>
        <translation>3 -&gt; 密钥不再被使用</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="827"/>
        <source>Revocation Failed</source>
        <translation>吊销失败</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="828"/>
        <source>Failed to revoke the subkey. Please try again.</source>
        <translation>吊销子密钥失败。请重试。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="831"/>
        <source>Revocation Successful</source>
        <translation>吊销成功</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="832"/>
        <source>The subkey has been successfully revoked.</source>
        <translation>子密钥成功吊销</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="119"/>
        <source>New Subkey...</source>
        <translation>新建子密钥...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="123"/>
        <source>Add ADSK(s)...</source>
        <translation>添加 ADSK...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="126"/>
        <source>Add</source>
        <translation>添加</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="138"/>
        <source>Actions for the selected keys</source>
        <translation>对选中密钥的操作</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="146"/>
        <source>Export...</source>
        <translation>导出...</translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="474"/>
        <source>%n Keys Selected</source>
        <translation>
            <numerusform>已选择 %n 个密钥</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="563"/>
        <source>Set Expiry...</source>
        <translation>设置过期时间...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="567"/>
        <source>Delete...</source>
        <translation>删除...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="571"/>
        <source>Revoke...</source>
        <translation>吊销...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="711"/>
        <source>Subkeys of a version 6 key cannot be exported without the primary key yet.</source>
        <translation>版本 6 密钥的子密钥目前尚无法在不含主密钥的情况下导出。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="767"/>
        <source>Export Subkeys</source>
        <translation>导出子密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="769"/>
        <source>Export the private subkey without the primary key?</source>
        <translation>是否在不含主密钥的情况下导出私钥子密钥？</translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="770"/>
        <source>Export %n private subkeys without the primary key?</source>
        <translation>
            <numerusform>是否导出 %n 个子密钥的私钥（不含主密钥）？</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="774"/>
        <source>The primary key&apos;s secret is left out: whoever holds the file can sign and decrypt with the exported subkeys, but cannot certify or change this key. Handle the file with care.</source>
        <translation>主密钥的私钥部分未包含在内：任何持有该文件的人都可以使用导出的子密钥进行签名和解密，但无法认证或修改此密钥。请妥善保管该文件。</translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="811"/>
        <source>&lt;h3&gt;You are about to delete %n subkeys:&lt;/h3&gt;&lt;br /&gt;&lt;b&gt;KeyID:&lt;/b&gt; %1&lt;br /&gt;&lt;br /&gt;This action is irreversible. Please confirm.</source>
        <translation>
            <numerusform>&lt;h3&gt;您即将删除 %n 个子密钥：&lt;/h3&gt;&lt;br /&gt;&lt;b&gt;密钥 ID：&lt;/b&gt; %1&lt;br /&gt;&lt;br /&gt;此操作不可逆。请确认。</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="830"/>
        <source>Deleting Subkey</source>
        <translation>删除子密钥</translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="853"/>
        <source>%n subkeys have been deleted.</source>
        <translation>
            <numerusform>%n 个子密钥已删除。</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="924"/>
        <source>&lt;h3&gt;Revoke Subkey Confirmation&lt;/h3&gt;&lt;br /&gt;&lt;b&gt;KeyID:&lt;/b&gt; %1&lt;br /&gt;&lt;br /&gt;Revoking these %n subkeys will make them permanently unusable. This action is &lt;b&gt;irreversible&lt;/b&gt;.&lt;br /&gt;Are you sure you want to revoke them?</source>
        <translation>
            <numerusform>&lt;h3&gt;子密钥吊销确认&lt;/h3&gt;&lt;br /&gt;&lt;b&gt;密钥 ID：&lt;/b&gt; %1&lt;br /&gt;&lt;br /&gt;吊销这 %n 个子密钥将使其永久不可用。此操作是 &lt;b&gt;不可逆的&lt;/b&gt;。&lt;br /&gt;您确定要吊销它们吗？</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="951"/>
        <source>Revoking Subkey</source>
        <translation>吊销子密钥</translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairSubkeyTab.cpp" line="970"/>
        <source>%n subkeys have been revoked.</source>
        <translation>
            <numerusform>%n 个子密钥已吊销。</numerusform>
        </translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::KeyPairUIDTab</name>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="65"/>
        <source>New UID</source>
        <translation>新 UID</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="80"/>
        <source>UIDs</source>
        <translation>UID</translation>
    </message>
    <message>
        <source>Signature of Selected UID</source>
        <translation type="vanished">所选 UID 的签名</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="143"/>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="166"/>
        <source>Name</source>
        <translation>名称</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="143"/>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="166"/>
        <source>Email</source>
        <translation>电子邮件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="143"/>
        <source>Comment</source>
        <translation>注释</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="143"/>
        <source>Index</source>
        <translation>索引号</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="166"/>
        <source>Key ID</source>
        <translation>密钥 ID</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="166"/>
        <source>Create Date</source>
        <translation>创建时间</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="167"/>
        <source>Expired Date</source>
        <translation>过期时间</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="295"/>
        <source>Never Expires</source>
        <translation>永不过期</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="328"/>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="338"/>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="513"/>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="525"/>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="592"/>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="613"/>
        <source>Invalid Operation</source>
        <translation>无效操作</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="329"/>
        <source>This is the only UID of a version 4 key. OpenPGP allows a key without UIDs, but a version 4 key keeps its usage, expiry and preferences in its UID self-signatures, so GpgFrontend could no longer use this key to sign or encrypt. Add another UID first if you want to replace this one.</source>
        <translation>这是一个版本 4 密钥的唯一 UID。OpenPGP 允许没有 UID 的密钥，但版本 4 密钥将其用途、有效期和偏好保存在 UID 的自签名中，因此删除后 GpgFrontend 将无法再使用此密钥进行签名或加密。如需替换此 UID，请先添加另一个 UID。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="347"/>
        <source>Are you sure that you want to delete the following UID?</source>
        <translation>您确定要删除以下 UID 吗？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="368"/>
        <source>Successfully deleted the UID.</source>
        <translation>成功删除 UID。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="372"/>
        <source>Deleting UID</source>
        <translation>删除 UID</translation>
    </message>
    <message>
        <source>Successfully set the Primary UID.</source>
        <translation type="vanished">成功设置主 UID。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="412"/>
        <source>Setting Primary UID</source>
        <translation>设置主 UID</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="437"/>
        <source>Certify User ID...</source>
        <translation>认证用户 ID...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="502"/>
        <source>Revoke Certification...</source>
        <translation>吊销认证...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="514"/>
        <source>Please select a certification before doing this operation.</source>
        <translation>请在进行此操作前选择一个认证。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="526"/>
        <source>To revoke the certification made by %1, you need its private key in the local database.</source>
        <translation>要吊销 %1 所做的认证，您需要其私钥位于本地数据库中。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="539"/>
        <source>Revoke Certification</source>
        <translation>吊销认证</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="541"/>
        <source>Are you sure that you want to revoke the following certification?</source>
        <translation>您确定要吊销以下认证吗？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="565"/>
        <source>The certification has been revoked.</source>
        <translation>该认证已被吊销。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="569"/>
        <source>Revoking Certification</source>
        <translation>正在吊销认证</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="599"/>
        <source>&lt;h3&gt;Revoke UID Confirmation&lt;/h3&gt;&lt;br /&gt;&lt;b&gt;UID:&lt;/b&gt; %1&lt;br /&gt;&lt;br /&gt;Revoking a UID will make it permanently unusable. This action is &lt;b&gt;irreversible&lt;/b&gt;.&lt;br /&gt;Are you sure you want to revoke this UID?</source>
        <translation>&lt;h3&gt;吊销 UID 确认&lt;/h3&gt;&lt;br /&gt;&lt;b&gt;UID:&lt;/b&gt; %1&lt;br /&gt;&lt;br /&gt;吊销 UID 将使其永久不可用。此操作是&lt;b&gt;不可逆的&lt;/b&gt;。&lt;br /&gt;您确定要吊销此 UID 吗？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="619"/>
        <source>0 -&gt; No Reason.</source>
        <translation>0 -&gt; 无理由。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="619"/>
        <source>4 -&gt; User ID is no longer valid.</source>
        <translation>4 -&gt; 用户 ID 不再有效。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="634"/>
        <source>Revocation Failed</source>
        <translation>吊销失败</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="635"/>
        <source>Failed to revoke the UID. Please try again.</source>
        <translation>吊销UID失败。请重试。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="639"/>
        <source>Revocation Successful</source>
        <translation>吊销成功</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="640"/>
        <source>The UID has been successfully revoked.</source>
        <translation>UID成功被吊销</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="644"/>
        <source>Revoking UID</source>
        <translation>吊销 UID</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="367"/>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="564"/>
        <source>Successful Operation</source>
        <translation>操作成功</translation>
    </message>
    <message>
        <source>Successfully added a new UID.</source>
        <translation type="vanished">成功添加了新的 UID。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="361"/>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="405"/>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="557"/>
        <source>Operation Failed</source>
        <translation>操作失败</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="406"/>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="558"/>
        <source>An error occurred during the operation.</source>
        <translation>操作过程中发生错误。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="339"/>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="614"/>
        <source>Cannot delete the Primary UID.</source>
        <translation>无法删除主要 UID。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="91"/>
        <source>Certifications of Selected User ID</source>
        <translation>所选用户 ID 的认证</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="344"/>
        <source>Deleting UIDs</source>
        <translation>删除 UID</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="349"/>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="392"/>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="544"/>
        <source>The action can not be undone.</source>
        <translation>该操作无法撤销。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="362"/>
        <source>An error occurred during the delete %1 operation.</source>
        <translation>删除 %1 操作期间出错。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="389"/>
        <source>Set Primary UID</source>
        <translation>设置主要 UID</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="390"/>
        <source>Are you sure that you want to set the Primary UID to?</source>
        <translation>您确定要将主要 UID 设置为:</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="434"/>
        <source>Set As Primary</source>
        <translation>设为主要</translation>
    </message>
    <message>
        <source>Sign UID</source>
        <translation type="vanished">签名 UID</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="440"/>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="606"/>
        <source>Revoke UID</source>
        <translation>吊销 UID</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="443"/>
        <source>Delete UID</source>
        <translation>删除 UID</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyPairUIDTab.cpp" line="593"/>
        <source>Please select one UID before doing this operation.</source>
        <translation>请在执行此操作前选择一个 UID。</translation>
    </message>
    <message>
        <source>Delete(Revoke) Key Signature</source>
        <translation type="vanished">删除（吊销）密钥签名</translation>
    </message>
    <message>
        <source>Please select one Key Signature before doing this operation.</source>
        <translation type="vanished">请在执行此操作前选择一个密钥签名。</translation>
    </message>
    <message>
        <source>To delete the signature, you need to have its corresponding public key in the local database.</source>
        <translation type="vanished">要删除签名，您需要在本地数据库中有其对应的公钥。</translation>
    </message>
    <message>
        <source>Deleting Key Signature</source>
        <translation type="vanished">删除密钥签名</translation>
    </message>
    <message>
        <source>Are you sure that you want to delete the following signature?</source>
        <translation type="vanished">您确定要删除以下签名吗？</translation>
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
        <translation>1 个月</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeySetExpireDateDialog.cpp" line="126"/>
        <source>%1 months</source>
        <translation>%1 个月</translation>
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
        <translation>子密钥到期日期</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeySetExpireDateDialog.cpp" line="151"/>
        <source>Key Expiration Date</source>
        <translation>密钥到期日期</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeySetExpireDateDialog.cpp" line="158"/>
        <source>The subkey can no longer sign or encrypt after this moment. You can extend it again later.</source>
        <translation>从此之后，子密钥将无法签名或加密。您可以稍后再次延长其有效期。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeySetExpireDateDialog.cpp" line="160"/>
        <source>The key can no longer sign or encrypt after this moment. You can extend it again later.</source>
        <translation>从此之后，密钥将无法签名或加密。您可以稍后再次延长其有效期。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeySetExpireDateDialog.cpp" line="199"/>
        <source>Validity Period</source>
        <translation>有效期</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeySetExpireDateDialog.cpp" line="200"/>
        <source>Expires On</source>
        <translation>到期日期</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeySetExpireDateDialog.cpp" line="236"/>
        <source>Currently set to never expire.</source>
        <translation>当前设置为永不过期。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeySetExpireDateDialog.cpp" line="241"/>
        <source>Currently expired since %1.</source>
        <translation>当前自 %1 起已过期。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeySetExpireDateDialog.cpp" line="243"/>
        <source>Currently expires %1 · %2 left</source>
        <translation>当前到期 %1 · 剩余 %2</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeySetExpireDateDialog.cpp" line="257"/>
        <source>Modify Subkey Expiration Date</source>
        <translation>修改子密钥到期日期</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeySetExpireDateDialog.cpp" line="258"/>
        <source>Modify Key Expiration Date</source>
        <translation>修改密钥到期日期</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeySetExpireDateDialog.cpp" line="281"/>
        <source>Will never expire.</source>
        <translation>将永不过期。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeySetExpireDateDialog.cpp" line="283"/>
        <source>The expiration date must be in the future.</source>
        <translation>到期日期必须是将来的日期。</translation>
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
        <translation>密钥对的到期日期已更新。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeySetExpireDateDialog.cpp" line="346"/>
        <source>Failure</source>
        <translation>失败</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeySetExpireDateDialog.cpp" line="347"/>
        <source>Failed to update the expire date of the key pair.</source>
        <translation>无法更新密钥对的到期日期。</translation>
    </message>
    <message>
        <source>Modified Expiration Date (Local Time)</source>
        <translation type="vanished">修改到期日期（本地时间）</translation>
    </message>
    <message>
        <source>No Expiration</source>
        <translation type="vanished">无到期时间</translation>
    </message>
    <message>
        <source>Modified Expiration Date</source>
        <translation type="vanished">修改到期日</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeySetExpireDateDialog.h" line="120"/>
        <source>Custom Date</source>
        <translation>自定义日期</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeySetExpireDateDialog.h" line="121"/>
        <source>3 Months</source>
        <translation>3 个月</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeySetExpireDateDialog.h" line="123"/>
        <source>6 Months</source>
        <translation>6 个月</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeySetExpireDateDialog.h" line="125"/>
        <source>1 Year</source>
        <translation>1年</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeySetExpireDateDialog.h" line="127"/>
        <source>2 Years</source>
        <translation>2年</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeySetExpireDateDialog.h" line="129"/>
        <source>5 Years</source>
        <translation>5年</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeySetExpireDateDialog.h" line="131"/>
        <source>10 Years</source>
        <translation>10年</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeySetExpireDateDialog.h" line="133"/>
        <source>Never Expires</source>
        <translation>永不过期</translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/dialog/keypair_details/KeySetExpireDateDialog.cpp" line="169"/>
        <source>The %n selected subkeys can no longer sign or encrypt after this moment. You can extend them again later.</source>
        <translation>
            <numerusform>所选的 %n 个子密钥在此时间之后将无法签名或加密。您可以稍后再次延长它们的有效期。</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeySetExpireDateDialog.cpp" line="252"/>
        <source>The selected subkeys currently expire at different times.</source>
        <translation>所选子密钥当前的到期时间各不相同。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeySetExpireDateDialog.cpp" line="349"/>
        <source>Updating Expiry</source>
        <translation>正在更新到期时间</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::KeyTableEmptyState</name>
    <message>
        <location filename="../../../../src/ui/widgets/KeyTableEmptyState.cpp" line="57"/>
        <source>No keys yet.

Use Key ▸ Generate Key to make one, or Key ▸ Import Key to bring in one you already have.</source>
        <translation>尚无密钥。

使用 密钥 ▸ 生成密钥 创建一个，或使用 密钥 ▸ 导入密钥 导入已有的密钥。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyTableEmptyState.cpp" line="63"/>
        <source>No key matches &quot;%1&quot;.

Clear the search to see every key again.</source>
        <translation>没有与“%1”匹配的密钥。

清除搜索以重新查看所有密钥。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyTableEmptyState.cpp" line="70"/>
        <source>This category has no keys yet.

Right-click a key in another tab and use Category to file it here.</source>
        <translation>此类别尚无密钥。

在另一个标签页中右键单击密钥，然后使用“类别”将其归类到此。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyTableEmptyState.cpp" line="76"/>
        <source>No key in this keyring belongs in this tab.</source>
        <translation>此密钥环中没有密钥属于此标签页。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::KeyUIDSignDialog</name>
    <message>
        <source>Signers</source>
        <translation type="vanished">签署人</translation>
    </message>
    <message>
        <source>Expire Date</source>
        <translation type="vanished">到期日期</translation>
    </message>
    <message>
        <source>Sign For Key&apos;s UID(s)</source>
        <translation type="vanished">为密钥的 UID 签名</translation>
    </message>
    <message>
        <source>Unsuccessful Operation</source>
        <translation type="vanished">不成功的操作</translation>
    </message>
    <message>
        <source>Signature operation failed for UID %1</source>
        <translation type="vanished">UID %1 的签名操作失败</translation>
    </message>
    <message>
        <source>Operation Complete</source>
        <translation type="vanished">操作完成</translation>
    </message>
    <message>
        <source>The signature operation of the UID is complete</source>
        <translation type="vanished">UID的签名操作完成</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyUIDSignDialog.cpp" line="67"/>
        <source>Certify Key</source>
        <translation>认证密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyUIDSignDialog.cpp" line="67"/>
        <source>Certify User ID</source>
        <translation>认证用户 ID</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyUIDSignDialog.cpp" line="78"/>
        <source>Say that you have checked this key belongs to the person it names. Compare the fingerprint with them first, in person or over a channel you trust.</source>
        <translation>声明您已核实此密钥属于其声称的人。请先与对方当面或通过您信任的渠道核对指纹。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyUIDSignDialog.cpp" line="95"/>
        <source>Key</source>
        <translation>密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyUIDSignDialog.cpp" line="95"/>
        <source>User ID</source>
        <translation>用户 ID</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyUIDSignDialog.cpp" line="99"/>
        <source>All %1 user IDs of this key are certified.</source>
        <translation>此密钥的全部 %1 个用户 ID 均已认证。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyUIDSignDialog.cpp" line="111"/>
        <source>Fingerprint</source>
        <translation>指纹</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyUIDSignDialog.cpp" line="113"/>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyUIDSignDialog.cpp" line="231"/>
        <source>Certifying</source>
        <translation>正在认证</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyUIDSignDialog.cpp" line="121"/>
        <source>Certifying Keys</source>
        <translation>认证密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyUIDSignDialog.cpp" line="131"/>
        <source>None of your private keys can certify. A key needs its primary secret key, and must not be expired, revoked or disabled.</source>
        <translation>您的私钥均无法进行认证。密钥需要其主私钥，且不得已过期、已吊销或已禁用。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyUIDSignDialog.cpp" line="137"/>
        <source>Certify with</source>
        <translation>认证所用密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyUIDSignDialog.cpp" line="149"/>
        <source>Expires</source>
        <translation>到期</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyUIDSignDialog.cpp" line="154"/>
        <source>Certify</source>
        <translation>认证</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyUIDSignDialog.cpp" line="178"/>
        <source>No Key Selected</source>
        <translation>未选择密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyUIDSignDialog.cpp" line="179"/>
        <source>Please check the key to certify with.</source>
        <translation>请检查用于认证的密钥。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyUIDSignDialog.cpp" line="208"/>
        <source>Certification Failed</source>
        <translation>认证失败</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyUIDSignDialog.cpp" line="209"/>
        <source>Failed to certify %1.</source>
        <translation>认证 %1 失败。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyUIDSignDialog.cpp" line="221"/>
        <source>Certification Complete</source>
        <translation>认证完成</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/keypair_details/KeyUIDSignDialog.cpp" line="223"/>
        <source>%1 has been certified.</source>
        <translation>%1 已认证。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::KeysPicker</name>
    <message>
        <location filename="../../../../src/ui/dialog/KeysPicker.cpp" line="66"/>
        <source>Default</source>
        <translation>默认</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeysPicker.cpp" line="74"/>
        <source>Only Public Key</source>
        <translation>只有公钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeysPicker.cpp" line="78"/>
        <source>Has Private Key</source>
        <translation>有私钥</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::LogViewDialog</name>
    <message>
        <location filename="../../../../src/ui/dialog/LogViewDialog.cpp" line="92"/>
        <location filename="../../../../src/ui/dialog/LogViewDialog.cpp" line="96"/>
        <source>Application Logs</source>
        <translation>应用程序日志</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/LogViewDialog.cpp" line="102"/>
        <source>No entries</source>
        <translation>无日志记录</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/LogViewDialog.cpp" line="112"/>
        <source>Filter logs…</source>
        <translation>筛选日志…</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/LogViewDialog.cpp" line="130"/>
        <source>Refresh</source>
        <translation>刷新</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/LogViewDialog.cpp" line="131"/>
        <source>Copy</source>
        <translation>复制</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/LogViewDialog.cpp" line="132"/>
        <source>Save</source>
        <translation>保存</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/LogViewDialog.cpp" line="133"/>
        <source>Clear View</source>
        <translation>清空视图</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/LogViewDialog.cpp" line="134"/>
        <source>Close</source>
        <translation>关闭</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/LogViewDialog.cpp" line="137"/>
        <source>Auto Refresh</source>
        <translation>自动刷新</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/LogViewDialog.cpp" line="249"/>
        <source>%1 entries</source>
        <translation>%1 条记录</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/LogViewDialog.cpp" line="260"/>
        <source>Save Logs</source>
        <translation>保存日志</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/LogViewDialog.cpp" line="263"/>
        <source>Text Files (*.txt);;All Files (*)</source>
        <translation>文本文件 (*.txt);;所有文件 (*)</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/LogViewDialog.cpp" line="269"/>
        <location filename="../../../../src/ui/dialog/LogViewDialog.cpp" line="280"/>
        <source>Save Failed</source>
        <translation>保存失败</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/LogViewDialog.cpp" line="270"/>
        <source>Unable to open file for writing.</source>
        <translation>无法打开文件进行写入。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/LogViewDialog.cpp" line="281"/>
        <source>Failed to save the log file.</source>
        <translation>无法保存日志文件。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/LogViewDialog.cpp" line="285"/>
        <source>Saved</source>
        <translation>已保存</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/LogViewDialog.cpp" line="286"/>
        <source>Logs have been saved successfully.</source>
        <translation>日志已成功保存。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::Lua::NativeSettingsPage</name>
    <message>
        <location filename="../../../../src/ui/lua/LuaMounts.cpp" line="192"/>
        <source>The module that provided this page is no longer active.</source>
        <translation>提供此页面的模块已不再活跃。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::MainWindow</name>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindow.cpp" line="175"/>
        <source>GUI Pinentry Not Found</source>
        <translation>未找到图形化 Pinentry</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindow.cpp" line="176"/>
        <source>No suitable *graphical* Pinentry program was found on your system.

Please install a GUI-based Pinentry (e.g., &apos;pinentry-qt&apos;, &apos;pinentry-gnome3&apos;, or &apos;pinentry-mac&apos; on macOS).

Without a GUI Pinentry, GnuPG cannot prompt you for passwords or passphrases.

After installing it, please restart GpgFrontend. The configuration file will be updated automatically.</source>
        <translation>系统中未找到合适的图形化 Pinentry 程序。

请安装一个基于图形界面的 Pinentry（例如：pinentry-qt、pinentry-gnome3，或在 macOS 上的 pinentry-mac）。

没有图形化 Pinentry，GnuPG 无法提示您输入密码或口令。

安装完成后，请重新启动 GpgFrontend，配置文件将自动更新。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindow.cpp" line="202"/>
        <source>Add To Category</source>
        <translation>添加到分类</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindow.cpp" line="287"/>
        <location filename="../../../../src/ui/main_window/MainWindow.cpp" line="290"/>
        <source>A critical error occurred while loading GpgFrontend.</source>
        <translation>加载 GpgFrontend 时发生严重错误。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindow.cpp" line="289"/>
        <source>Loading Failed</source>
        <translation>加载失败</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindow.cpp" line="470"/>
        <source>Remove From This Category</source>
        <translation>从该分类移除</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindow.cpp" line="504"/>
        <source>New Category...</source>
        <translation>新建分类...</translation>
    </message>
    <message>
        <source>New Category</source>
        <translation type="vanished">新建分类</translation>
    </message>
    <message>
        <source>Category name:</source>
        <translation type="vanished">分类名称：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindow.cpp" line="537"/>
        <source>Name: %1</source>
        <translation>名称: %1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindow.cpp" line="538"/>
        <source>Path: %1</source>
        <translation>路径: %1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindow.cpp" line="551"/>
        <source>Invalid Key Databases</source>
        <translation>无效的密钥数据库</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindow.cpp" line="556"/>
        <source>Detected %1 invalid key database(s).</source>
        <translation>检测到 %1 个无效的密钥数据库。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindow.cpp" line="559"/>
        <source>The application cannot load these databases. Please review the details below and fix the issues in the GnuPG Controller.</source>
        <translation>应用程序无法加载这些数据库。请查看下面的详细信息并修复 GnuPG Controller 中的问题。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="109"/>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="251"/>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="290"/>
        <source>Error</source>
        <translation>错误</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="269"/>
        <source>Warning</source>
        <translation>警告</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="316"/>
        <source>Invalid KeyPair</source>
        <translation>无效的密钥对</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="332"/>
        <source>The selected keypair cannot be used for encryption.</source>
        <translation>所选的密钥对不能用于加密。</translation>
    </message>
    <message>
        <source>Instant Messaging</source>
        <translation type="vanished">即时通讯</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="736"/>
        <source>Encoding</source>
        <translation>编码</translation>
    </message>
    <message>
        <source>Container Format</source>
        <translation type="vanished">容器格式</translation>
    </message>
    <message>
        <source>Message Book</source>
        <translation type="vanished">消息簿</translation>
    </message>
    <message>
        <source>Shared phrase (Argon2id)</source>
        <translation type="vanished">共享口令（Argon2id）</translation>
    </message>
    <message>
        <source>Default — no shared phrase set</source>
        <translation type="vanished">默认 — 未设置共享口令</translation>
    </message>
    <message>
        <source>Book Fingerprint</source>
        <translation type="vanished">消息簿指纹</translation>
    </message>
    <message>
        <source>Set a Phrase</source>
        <translation type="vanished">设置短语</translation>
    </message>
    <message>
        <source>Settings → Instant Messaging</source>
        <translation type="vanished">设置 → 即时通讯</translation>
    </message>
    <message>
        <source>OpenPGP Payload</source>
        <translation type="vanished">OpenPGP 载荷</translation>
    </message>
    <message>
        <source>%1 bytes</source>
        <translation type="vanished">%1 字节</translation>
    </message>
    <message>
        <source>Token Length</source>
        <translation type="vanished">令牌长度</translation>
    </message>
    <message>
        <source>%1 characters</source>
        <translation type="vanished">%1 字符</translation>
    </message>
    <message>
        <source>Wire Overhead</source>
        <translation type="vanished">线路开销</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="110"/>
        <source>Failed to finalize output file:

%1</source>
        <translation>无法完成输出文件:

%1</translation>
    </message>
    <message>
        <source>The operation succeeded, but GpgFrontend failed to finalize one or more output files.

Temporary output files have been cleaned up. Original files were kept unchanged.</source>
        <translation type="vanished">操作成功，但 GpgFrontend 无法完成一个或多个输出文件。

临时输出文件已被清理。原始文件保持不变。</translation>
    </message>
    <message>
        <source>The operation succeeded, but GpgFrontend failed to finalize one or more output files.

These output files were already written before the failure:
%1

The remaining temporary output files have been cleaned up.</source>
        <translation type="vanished">操作已成功，但 GpgFrontend 未能完成一个或多个输出文件。

以下输出文件在失败前已经写入：
%1

其余临时输出文件已清理。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="252"/>
        <source>Cannot read from the following files:

%1</source>
        <translation>无法读取下列文件:

%1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="265"/>
        <source>The target file &quot;%1&quot; already exists.

It will only be replaced after the operation succeeds.
Do you want to continue?</source>
        <translation>目标文件 &quot;%1&quot; 已存在。

它只有在操作成功后才会被替换。
您想要继续吗？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="291"/>
        <source>Cannot write to the following files:

%1</source>
        <translation>无法写入下列文件:

%1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="318"/>
        <source>For example the Following Key:</source>
        <translation>例如以下密钥：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="340"/>
        <source>Cannot Encrypt</source>
        <translation>无法加密</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="360"/>
        <source>Confirm Recipients</source>
        <translation>确认接收者</translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="363"/>
        <source>Encrypt to %n recipients?</source>
        <translation>
            <numerusform>加密给 %n 个接收者？</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="364"/>
        <source>Each recipient will be able to see the key IDs of all the others.</source>
        <translation>每个接收者都能看到其他所有接收者的密钥 ID。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="386"/>
        <source>Mixed Recipient Types</source>
        <translation>混合的接收者类型</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="388"/>
        <source>Some recipients use post-quantum encryption and others do not.</source>
        <translation>部分接收者使用后量子加密，其他接收者没有。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="396"/>
        <source>Encrypt Anyway</source>
        <translation>仍然加密</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="409"/>
        <source>Key Databases Changed</source>
        <translation>密钥数据库已更改</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="410"/>
        <source>The key databases changed while this operation was being prepared, so it was not started. Please check the selected keys and try again.</source>
        <translation>准备此操作期间密钥数据库发生了更改，因此操作未启动。请检查所选密钥并重试。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="504"/>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="706"/>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="922"/>
        <location filename="../../../../src/ui/main_window/MainWindowSlotFunction.cpp" line="493"/>
        <source>Encrypting</source>
        <translation>加密</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="556"/>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="565"/>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="944"/>
        <location filename="../../../../src/ui/main_window/MainWindowSlotFunction.cpp" line="428"/>
        <source>Decrypting</source>
        <translation>正在解密</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="763"/>
        <location filename="../../../../src/ui/main_window/MainWindowSlotFunction.cpp" line="668"/>
        <source>The current tab has no text document to receive the result.</source>
        <translation>当前标签页没有可以接收结果的文本文档。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="305"/>
        <source>No Key Checked</source>
        <translation>未勾选任何密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="306"/>
        <source>Please check the key in the key toolbox on the right.</source>
        <translation>请勾选右侧密钥工具箱中的密钥。</translation>
    </message>
    <message>
        <source>No Message Book Phrase Set</source>
        <translation type="vanished">未设置消息簿短语</translation>
    </message>
    <message>
        <source>You have not set a Message Book phrase.</source>
        <translation type="vanished">您尚未设置消息簿短语。</translation>
    </message>
    <message>
        <source>Instant messages are hidden using a shared &quot;Message Book&quot;. Without a phrase, GpgFrontend falls back to the built-in default book and that book ships in every copy of the program. It hides the format from a simple scanner, but anyone who knows GpgFrontend can still recognise your message for what it is.

Your message is OpenPGP-encrypted either way; what is at stake here is only whether it is recognisable as an encrypted message at all.

To get that, set a phrase and share it privately with the person you are writing to. You must both use exactly the same one.</source>
        <translation type="vanished">即时消息通过共享的“消息簿”隐藏。如果没有设置短语，GpgFrontend 将回退到内置的默认消息簿，该消息簿随程序的每个副本提供。它可以对简单的扫描器隐藏格式，但任何了解 GpgFrontend 的人仍然可以识别出您的消息是什么。

无论如何，您的消息都是经过 OpenPGP 加密的；这里的关键仅在于它是否完全可被识别为加密消息。

要做到这一点，请设置一个短语，并与您通信的人私下分享。你们双方必须使用完全相同的短语。</translation>
    </message>
    <message>
        <source>Open Settings…</source>
        <translation type="vanished">打开设置…</translation>
    </message>
    <message>
        <source>Continue with Default</source>
        <translation type="vanished">使用默认值继续</translation>
    </message>
    <message>
        <source>Continue, Don&apos;t Ask Again</source>
        <translation type="vanished">继续，不再询问</translation>
    </message>
    <message>
        <source>Message Too Long</source>
        <translation type="vanished">消息过长</translation>
    </message>
    <message>
        <source>This message is too long to send as an instant message.

The encrypted message is %1 bytes, and the instant-messaging format carries at most %2. Shorten the text, or send it as a normal OpenPGP message instead.</source>
        <translation type="vanished">此消息过长，无法作为即时消息发送。

加密消息为 %1 字节，即时消息格式最多承载 %2。请缩短文本，或改为发送普通 OpenPGP 消息。</translation>
    </message>
    <message>
        <source>Failed to prepare the instant message: the encrypted message could not be converted into a token.</source>
        <translation type="vanished">准备即时消息失败：加密消息无法转换为令牌。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="723"/>
        <source>Encrypt Sign</source>
        <translation>加密签名</translation>
    </message>
    <message>
        <source>Message encrypted and signed for instant messaging.</source>
        <translation type="vanished">消息已加密并签名，用于即时消息发送。</translation>
    </message>
    <message>
        <source>Message encrypted for instant messaging.</source>
        <translation type="vanished">消息已加密，用于即时消息发送。</translation>
    </message>
    <message>
        <source>An Instant Messaging section followed by the OpenPGP result.</source>
        <translation type="vanished">即时消息部分后随 OpenPGP 结果。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="793"/>
        <source>Checking Message</source>
        <translation>正在检查消息</translation>
    </message>
    <message>
        <source>Preparing Instant Message</source>
        <translation type="vanished">正在准备即时消息</translation>
    </message>
    <message>
        <source>Failed to decrypt instant message.</source>
        <translation type="vanished">解密即时消息失败。</translation>
    </message>
    <message>
        <source>Instant message decrypted (not signed).</source>
        <translation type="vanished">即时消息已解密（未签名）。</translation>
    </message>
    <message>
        <source>Instant message decrypted.</source>
        <translation type="vanished">即时消息已解密。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="959"/>
        <source>The selected key contains a key that does not actually have a sign usage.</source>
        <translation>所选密钥包含一个实际上没有签名用法的密钥。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="534"/>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="992"/>
        <location filename="../../../../src/ui/main_window/MainWindowSlotFunction.cpp" line="528"/>
        <source>Signing</source>
        <translation>正在签名</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="391"/>
        <source>The message key is encrypted to every recipient, so anyone able to break the classical recipients&apos; encryption can read the whole message: the post-quantum protection does not hold for it. To keep that protection, encrypt separately for the post-quantum recipients.</source>
        <translation>消息密钥会为每个接收者分别加密，因此能够破解经典接收者加密的人可以读取整条消息：后量子保护对它不再成立。如需保留这一保护，请为后量子接收者单独加密。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="634"/>
        <source>Decrypt Verify</source>
        <translation>解密并验证</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="749"/>
        <source>The encoder did not return text.</source>
        <translation>编码器没有返回文本。</translation>
    </message>
    <message>
        <source>Message encrypted, signed and encoded.</source>
        <translation type="vanished">消息已加密、签名并编码。</translation>
    </message>
    <message>
        <source>Message encrypted and encoded.</source>
        <translation type="vanished">消息已加密并编码。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="811"/>
        <source>The message could not be decoded.</source>
        <translation>无法解码该消息。</translation>
    </message>
    <message>
        <source>Failed to decrypt the decoded message.</source>
        <translation type="vanished">无法解密已解码的消息。</translation>
    </message>
    <message>
        <source>Decoded message decrypted (not signed).</source>
        <translation type="vanished">解码消息已解密（未签名）。</translation>
    </message>
    <message>
        <source>Decoded message decrypted.</source>
        <translation type="vanished">已解码消息已解密。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="1018"/>
        <source>File to be Verified</source>
        <translation>待验证文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="1019"/>
        <source>Please provide An ABSOLUTE Path 
If Data And Signature is COMBINED within a single file, KEEP THIS EMPTY: </source>
        <translation>请提供绝对路径
如果数据和签名合并于单个文件中，请留空：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="579"/>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="1045"/>
        <location filename="../../../../src/ui/main_window/MainWindowSlotFunction.cpp" line="455"/>
        <source>Verifying</source>
        <translation>正在验证</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="624"/>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="706"/>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="1084"/>
        <location filename="../../../../src/ui/main_window/MainWindowSlotFunction.cpp" line="584"/>
        <source>Encrypting and Signing</source>
        <translation>正在加密和签名</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="643"/>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="656"/>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="1107"/>
        <location filename="../../../../src/ui/main_window/MainWindowSlotFunction.cpp" line="603"/>
        <source>Decrypting and Verifying</source>
        <translation>正在解密和验证</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowSlotFunction.cpp" line="276"/>
        <source>Missing Keys</source>
        <translation>密钥缺失</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowSlotFunction.cpp" line="277"/>
        <source>Some signatures cannot be verified because the corresponding keys are missing.

The following fingerprints are missing:
%1

Would you like to fetch these keys from the key server?</source>
        <translation>由于缺少相应的密钥，有些签名无法验证。

缺少以下指纹：
%1

您想从密钥服务器获取这些密钥吗？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowSlotFunction.cpp" line="297"/>
        <source>Verification Incomplete</source>
        <translation>验证未完成</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowSlotFunction.cpp" line="298"/>
        <source>Verification was incomplete due to missing keys. You can manually import the keys later.</source>
        <translation>由于缺少密钥，验证不完整。您可以稍后手动导入密钥。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowSlotFunction.cpp" line="152"/>
        <source>Localize</source>
        <translation>本地化</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowSlotFunction.cpp" line="155"/>
        <source>UTC</source>
        <translation>UTC</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowSlotFunction.cpp" line="166"/>
        <source>Local Time</source>
        <translation>当地时间</translation>
    </message>
    <message>
        <source>OK</source>
        <translation type="vanished">确定</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="859"/>
        <location filename="../../../../src/ui/main_window/MainWindowSlotFunction.cpp" line="310"/>
        <source>No operation result available.</source>
        <translation>没有可用的操作结果。</translation>
    </message>
    <message>
        <source>FAILED</source>
        <translation type="vanished">失败</translation>
    </message>
    <message>
        <source>WARNING</source>
        <translation type="vanished">警告</translation>
    </message>
    <message>
        <source>Object: %1</source>
        <translation type="vanished">对象: %1</translation>
    </message>
    <message>
        <source>Summary</source>
        <translation type="vanished">摘要</translation>
    </message>
    <message>
        <source>Total operations: %1</source>
        <translation type="vanished">总操作数: %1</translation>
    </message>
    <message>
        <source>Failed objects: %1</source>
        <translation type="vanished">失败的对象: %1</translation>
    </message>
    <message>
        <source>Warning objects: %1</source>
        <translation type="vanished">警告的对象: %1</translation>
    </message>
    <message>
        <source>Details</source>
        <translation type="vanished">详情</translation>
    </message>
    <message>
        <source>Email Operation Failed</source>
        <translation type="vanished">电子邮件操作失败</translation>
    </message>
    <message>
        <source>The operation could not be completed. See the reason and suggested solutions below.</source>
        <translation type="vanished">操作无法完成。请参阅下方的原因和建议解决方案。</translation>
    </message>
    <message>
        <source>Report</source>
        <translation type="vanished">报告</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowSlotFunction.cpp" line="374"/>
        <source>Unsupported Operation</source>
        <translation>不支持的操作</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowSlotFunction.cpp" line="419"/>
        <source>The decrypt operation for the tab type &apos;%1&apos; is not supported.</source>
        <translation>不支持对标签类型 &apos;%1&apos; 的解密操作。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowSlotFunction.cpp" line="441"/>
        <source>The verify operation for the tab type &apos;%1&apos; is not supported.</source>
        <translation>不支持对标签类型 &apos;%1&apos; 的验证操作。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowSlotFunction.cpp" line="473"/>
        <source>The encryption operation for the tab type &apos;%1&apos; is not supported.</source>
        <translation>不支持对标签类型 &apos;%1&apos; 的加密操作。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowSlotFunction.cpp" line="479"/>
        <location filename="../../../../src/ui/main_window/MainWindowSlotFunction.cpp" line="510"/>
        <location filename="../../../../src/ui/main_window/MainWindowSlotFunction.cpp" line="545"/>
        <location filename="../../../../src/ui/main_window/MainWindowSlotFunction.cpp" line="567"/>
        <source>No Key Selected</source>
        <translation>未选择任何密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowSlotFunction.cpp" line="480"/>
        <source>Please select a key for encryption.</source>
        <translation>请选择用于加密的密钥。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowSlotFunction.cpp" line="502"/>
        <source>The sign operation for the tab type &apos;%1&apos; is not supported.</source>
        <translation>不支持对标签类型 &apos;%1&apos; 的签名操作。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowSlotFunction.cpp" line="511"/>
        <location filename="../../../../src/ui/main_window/MainWindowSlotFunction.cpp" line="568"/>
        <source>Please select a key for signing this document.</source>
        <translation>请选择用于签名此文档的密钥。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowSlotFunction.cpp" line="517"/>
        <location filename="../../../../src/ui/main_window/MainWindowSlotFunction.cpp" line="574"/>
        <source>Please select only one key to sign this document.</source>
        <translation>请仅选择一个密钥来签名此文档。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowSlotFunction.cpp" line="537"/>
        <source>The encrypt and sign operation for the tab type &apos;%1&apos; is not supported.</source>
        <translation>不支持对标签类型 &apos;%1&apos; 的加密和签名操作。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowSlotFunction.cpp" line="546"/>
        <source>Please select a key for encrypting this document.</source>
        <translation>请选择用于加密此文档的密钥。</translation>
    </message>
    <message>
        <source>Please select a key for encrypt the EML.</source>
        <translation type="vanished">请选择用于加密该EML的密钥。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowSlotFunction.cpp" line="595"/>
        <source>The decrypt and verify operation for the tab type &apos;%1&apos; is not supported.</source>
        <translation>不支持对标签类型 &apos;%1&apos; 的解密和验证操作。</translation>
    </message>
    <message>
        <source>Please select a key for signing the EML.</source>
        <translation type="vanished">请选择用于签名该EML的密钥。</translation>
    </message>
    <message>
        <source>Successful: %1</source>
        <translation type="vanished">成功: %1</translation>
    </message>
    <message>
        <source>Warnings: %1</source>
        <translation type="vanished">警告: %1</translation>
    </message>
    <message>
        <source>Failures: %1</source>
        <translation type="vanished">失败: %1</translation>
    </message>
    <message>
        <source>Operation Failed</source>
        <translation type="vanished">操作失败。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowSlotFunction.cpp" line="516"/>
        <location filename="../../../../src/ui/main_window/MainWindowSlotFunction.cpp" line="573"/>
        <source>Multiple Keys Selected</source>
        <translation>已选择多个密钥</translation>
    </message>
    <message>
        <source>Please select only one key to sign the EML.</source>
        <translation type="vanished">请只选择一个密钥来签名邮件。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowCommands.cpp" line="336"/>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="92"/>
        <source>Save File</source>
        <translation>保存文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowCommands.cpp" line="337"/>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="93"/>
        <source>Save the current File</source>
        <translation>保存当前文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowCommands.cpp" line="340"/>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="98"/>
        <source>Save As</source>
        <translation>另存为</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowCommands.cpp" line="341"/>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="99"/>
        <source>Save the current File as...</source>
        <translation>将当前文件另存为...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="104"/>
        <source>Print</source>
        <translation>打印</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="105"/>
        <source>Print Document</source>
        <translation>打印文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="122"/>
        <source>Manage Profiles...</source>
        <translation>管理配置文件...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="123"/>
        <source>See every profile on this computer, and open, rename or remove one</source>
        <translation>查看此计算机上的所有配置文件，并打开、重命名或删除一个</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="131"/>
        <source>New Profile...</source>
        <translation>新建配置文件...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="132"/>
        <source>Start an empty profile on this computer, with its own settings and keys</source>
        <translation>在此计算机上启动一个空配置文件，带有其自身设置和密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="138"/>
        <source>New Temporary Profile</source>
        <translation>新建临时配置文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="139"/>
        <source>Start an empty, throwaway profile in a new window. Everything in it is destroyed when that window closes.</source>
        <translation>在新窗口中启动一个空的临时配置文件。窗口关闭时，其中的所有内容都会被销毁。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="150"/>
        <source>Open Profile File...</source>
        <translation>打开配置文件文件...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="151"/>
        <source>Work inside a profile file, leaving it a file. Nothing is added to this computer, and your changes go back into the same file.</source>
        <translation>在配置文件中工作，将其保留为文件。不会添加到此计算机，您的更改会保存回同一文件。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="162"/>
        <source>Import Profile File...</source>
        <translation>导入配置文件文件...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="163"/>
        <source>Copy a profile file into a new profile kept on this computer. The file is not used again afterwards.</source>
        <translation>将配置文件文件复制到保留在此计算机上的新配置文件中。之后不再使用该原始文件。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="169"/>
        <source>Export This Profile...</source>
        <translation>导出此配置文件...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="170"/>
        <source>Write the profile this window is using out to a new profile file, to carry elsewhere or keep as a backup</source>
        <translation>将此窗口使用的配置文件写入新的配置文件文件，以便携带到其他地方或作为备份保存</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="176"/>
        <source>Quit</source>
        <translation>退出</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="177"/>
        <source>Quit Program</source>
        <translation>退出程序</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="181"/>
        <source>Undo</source>
        <translation>撤消</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="182"/>
        <source>Undo Last Edit Action</source>
        <translation>撤消上次编辑操作</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="185"/>
        <source>Redo</source>
        <translation>重做</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="186"/>
        <source>Redo Last Edit Action</source>
        <translation>重做上次编辑操作</translation>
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
        <translation>缩小</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="195"/>
        <source>Zoom out</source>
        <translation>缩小</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="199"/>
        <source>Paste</source>
        <translation>粘贴</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="200"/>
        <source>Paste Text From Clipboard</source>
        <translation>从剪贴板粘贴文本</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="204"/>
        <source>Cut</source>
        <translation>剪切</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="205"/>
        <source>Cut the current selection&apos;s contents to the clipboard</source>
        <translation>将当前选择的内容剪切到剪贴板</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="210"/>
        <source>Copy</source>
        <translation>复制</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="211"/>
        <source>Copy the current selection&apos;s contents to the clipboard</source>
        <translation>将当前选择的内容复制到剪贴板</translation>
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
        <translation>全选</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="221"/>
        <source>Select the whole text</source>
        <translation>选择整个文本</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="225"/>
        <source>Find</source>
        <translation>查找</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="226"/>
        <source>Find a word</source>
        <translation>找一个词</translation>
    </message>
    <message>
        <source>Right-to-Left</source>
        <translation type="vanished">从右到左</translation>
    </message>
    <message>
        <source>Lay this tab&apos;s text out from right to left, the way Arabic, Hebrew and Persian read</source>
        <translation type="vanished">将此选项卡的文本按从右到左排列，与阿拉伯语、希伯来语和波斯语的阅读方向一致</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="230"/>
        <source>Remove spacing</source>
        <translation>删除间距</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="232"/>
        <source>Remove double linebreaks, e.g. in pasted text from Web Mailer</source>
        <translation>删除双换行符，例如在来自 Web Mailer 的粘贴文本中</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowCommands.cpp" line="390"/>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="237"/>
        <source>Settings</source>
        <translation>设置</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowCommands.cpp" line="391"/>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="238"/>
        <source>Open settings dialog</source>
        <translation>打开设置对话框</translation>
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
        <translation>加密消息</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowCommands.cpp" line="368"/>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="255"/>
        <source>Encrypt and Sign Message</source>
        <translation>加密和签名消息</translation>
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
        <translation>解密消息</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowCommands.cpp" line="374"/>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="269"/>
        <source>Decrypt and Verify Message</source>
        <translation>解密和验证消息</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowCommands.cpp" line="358"/>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="275"/>
        <source>Sign</source>
        <translation>签名</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowCommands.cpp" line="328"/>
        <source>Crypto</source>
        <translation>加密</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowCommands.cpp" line="359"/>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="276"/>
        <source>Sign Message</source>
        <translation>签名消息</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowCommands.cpp" line="362"/>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="281"/>
        <source>Verify</source>
        <translation>验证</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowCommands.cpp" line="363"/>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="282"/>
        <source>Verify Message</source>
        <translation>验证消息</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowCommands.cpp" line="379"/>
        <source>Encrypt and Encode</source>
        <translation>加密并编码</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowCommands.cpp" line="380"/>
        <source>Encrypt the message, then encode it with a module&apos;s encoder</source>
        <translation>加密消息，然后使用模块的编码器进行编码。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowCommands.cpp" line="395"/>
        <source>Message</source>
        <translation>消息</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="288"/>
        <source>Sym. Encrypt</source>
        <translation>对称加密</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="289"/>
        <source>Encrypt Message (Symmetric)</source>
        <translation>加密消息（对称）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="299"/>
        <source>New Keypair</source>
        <translation>新密钥对</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="300"/>
        <source>Generate KeyPair</source>
        <translation>生成密钥对</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="308"/>
        <source>Quick Generate</source>
        <translation>快速生成</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="309"/>
        <source>Generate a key pair in one click, with the default profile and user ID pattern from Settings</source>
        <translation>一键生成密钥对，使用设置中的默认配置文件和用户 ID 模式</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="316"/>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="451"/>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="608"/>
        <source>File</source>
        <translation>文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="318"/>
        <source>Import New Key From File</source>
        <translation>从文件导入新密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="324"/>
        <source>Clipboard</source>
        <translation>剪贴板</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="326"/>
        <source>Import New Key From Clipboard</source>
        <translation>从剪贴板导入新密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="332"/>
        <source>Editor</source>
        <translation>编辑器</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="333"/>
        <source>Import New Key From Editor</source>
        <translation>从编辑器导入新密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowCommands.cpp" line="387"/>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="338"/>
        <source>Manage Keys</source>
        <translation>管理密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowCommands.cpp" line="388"/>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="339"/>
        <source>Open Key Management</source>
        <translation>打开密钥管理器</translation>
    </message>
    <message>
        <source>Clear Password Cache</source>
        <translation type="vanished">清除密码缓存</translation>
    </message>
    <message>
        <source>Clear Password Cache of GnuPG</source>
        <translation type="vanished">清除 GnuPG 的密码缓存</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="351"/>
        <source>Open Smart Card Controller</source>
        <translation>打开智能卡控制器</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="352"/>
        <source>Open Smart Card Controller Dialog</source>
        <translation>打开智能卡控制器窗口</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="376"/>
        <source>Show Application Log</source>
        <translation>显示应用程序日志</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="377"/>
        <source>Show the application log view</source>
        <translation>显示应用程序日志视图</translation>
    </message>
    <message>
        <source>IM Encrypt</source>
        <translation type="vanished">IM 加密</translation>
    </message>
    <message>
        <source>Encrypt the current text into a compact, single-line format that is safe to paste into instant messengers. Recipients decrypt it with the normal Decrypt action.</source>
        <translation type="vanished">将当前文本加密为紧凑的单行格式，可安全粘贴到即时通讯软件中。接收者使用常规的“解密”操作进行解密。</translation>
    </message>
    <message>
        <source>IM Encrypt &amp;&amp; Sign</source>
        <translation type="vanished">IM 加密 &amp;&amp; 签名</translation>
    </message>
    <message>
        <source>Encrypt and sign the current text into a compact, single-line format that is safe to paste into instant messengers. Recipients decrypt and verify it with the normal Decrypt &amp; Verify action.</source>
        <translation type="vanished">将当前文本加密并签名为紧凑的单行格式，可安全粘贴到即时通讯软件中。接收者使用常规的“解密并验证(&amp;V)”操作进行解密和验证。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowCommands.cpp" line="334"/>
        <location filename="../../../../src/ui/main_window/MainWindowCommands.cpp" line="393"/>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="453"/>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="616"/>
        <source>Open</source>
        <translation>打开</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="458"/>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="623"/>
        <source>Workspace</source>
        <translation>工作空间</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="536"/>
        <source>Profiles</source>
        <translation>配置文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="541"/>
        <source>Open Recent</source>
        <translation>打开最近</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="560"/>
        <source>Advanced</source>
        <translation>高级</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="616"/>
        <source>Open a file or directory</source>
        <translation>打开文件或目录</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="624"/>
        <source>Open a text editor or file panel</source>
        <translation>打开文本编辑器或文件面板</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="646"/>
        <source>Import</source>
        <translation>导入</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="647"/>
        <source>Import a key from file, editor, or clipboard</source>
        <translation>从文件、编辑器或剪贴板导入密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="672"/>
        <source>Text Tools</source>
        <translation>文本工具</translation>
    </message>
    <message>
        <source>Profile: %1  (temporary)</source>
        <translation type="vanished">配置文件：%1（临时）</translation>
    </message>
    <message>
        <source>Profile: %1</source>
        <translation type="vanished">配置文件：%1</translation>
    </message>
    <message>
        <source>Opened from a file, and not kept on this computer. Closing asks whether to save the changes back into it.</source>
        <translation type="vanished">从文件打开，不保留在此计算机上。关闭时会询问是否将更改保存回文件。</translation>
    </message>
    <message>
        <source>This window&apos;s profile — its own settings, keys and saved state</source>
        <translation type="vanished">此窗口的配置文件——其自身的设置、密钥和保存状态</translation>
    </message>
    <message>
        <source>Current OpenPGP backend and version</source>
        <translation type="vanished">当前 OpenPGP 后端和版本</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="819"/>
        <source>Status Panel</source>
        <translation>状态面板</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowSlotUI.cpp" line="155"/>
        <source>Open Profile File</source>
        <translation>打开配置文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowSlotUI.cpp" line="192"/>
        <location filename="../../../../src/ui/main_window/MainWindowSlotUI.cpp" line="252"/>
        <source>Cannot Open Profile</source>
        <translation>无法打开配置文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowSlotUI.cpp" line="230"/>
        <source>Nothing opened yet</source>
        <translation>尚未打开任何内容</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowSlotUI.cpp" line="243"/>
        <source>%1  (open in another window)</source>
        <translation>%1（在另一个窗口中打开）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowSlotUI.cpp" line="325"/>
        <location filename="../../../../src/ui/main_window/MainWindowSlotUI.cpp" line="344"/>
        <source>Cannot Export Profile</source>
        <translation>无法导出配置文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowSlotUI.cpp" line="326"/>
        <source>The application key is not available, so the profile could not be packed.</source>
        <translation>应用程序密钥不可用，因此无法打包配置文件。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowSlotUI.cpp" line="334"/>
        <source>Exporting Profile</source>
        <translation>正在导出配置文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowSlotUI.cpp" line="353"/>
        <source>&quot;%1&quot; was saved as an encrypted backup.</source>
        <translation>“%1”已保存为加密备份。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowSlotUI.cpp" line="368"/>
        <source>Keep your passphrase safe. Without it, this file cannot be opened, and it cannot be recovered.</source>
        <translation>请妥善保管您的口令。没有它，此文件将无法打开，也无法恢复。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowSlotUI.cpp" line="372"/>
        <source>Show in Folder</source>
        <translation>在文件夹中显示</translation>
    </message>
    <message>
        <source>&quot;%1&quot; was written to a single file.</source>
        <translation type="vanished">“%1”已写入单个文件。</translation>
    </message>
    <message>
        <source>Left out</source>
        <translation type="vanished">未包含</translation>
    </message>
    <message>
        <source>A profile file only carries the profile itself.</source>
        <translation type="vanished">配置文件仅携带配置文件本身。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowSlotUI.cpp" line="370"/>
        <source>Done</source>
        <translation>完成</translation>
    </message>
    <message>
        <source>These were not included, because a profile file only carries the profile itself: %1</source>
        <translation type="vanished">这些未被包含，因为配置文件仅携带配置文件本身：%1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowSlotUI.cpp" line="352"/>
        <source>Profile Exported</source>
        <translation>配置文件已导出</translation>
    </message>
    <message>
        <source>&quot;%1&quot; was written to:</source>
        <translation type="vanished">“%1” 已写入：</translation>
    </message>
    <message>
        <source>It can only be opened with the passphrase you chose. There is no way to recover it.</source>
        <translation type="vanished">它只能使用您选择的口令打开。无法恢复该口令。</translation>
    </message>
    <message>
        <source>It is not protected: anyone who gets this file can read the keys inside it.</source>
        <translation type="vanished">它未受保护：任何获取此文件的人都可以读取其中的密钥。</translation>
    </message>
    <message>
        <source>Successful Operation</source>
        <translation type="vanished">操作成功</translation>
    </message>
    <message>
        <source>Clear password cache successfully</source>
        <translation type="vanished">清除密码缓存成功</translation>
    </message>
    <message>
        <source>Failed Operation</source>
        <translation type="vanished">操作失败</translation>
    </message>
    <message>
        <source>Failed to clear password cache of GnuPG</source>
        <translation type="vanished">无法清除 GnuPG 的密码缓存</translation>
    </message>
    <message>
        <source>Engine: %1</source>
        <translation type="vanished">引擎: %1</translation>
    </message>
    <message>
        <source>Engine: %1 %2</source>
        <translation type="vanished">引擎: %1 %2</translation>
    </message>
    <message>
        <source>Reload All Components</source>
        <translation type="vanished">重新加载所有组件</translation>
    </message>
    <message>
        <source>Reload All GnuPG&apos;s Components</source>
        <translation type="vanished">重新加载所有 GnuPG 的组件</translation>
    </message>
    <message>
        <source>Reload all the GnuPG&apos;s components successfully</source>
        <translation type="vanished">成功重新加载所有 GnuPG 组件</translation>
    </message>
    <message>
        <source>Failed to reload all or one of the GnuPG&apos;s component(s)</source>
        <translation type="vanished">未能重新加载所有或其中一个 GnuPG 组件</translation>
    </message>
    <message>
        <source>Restart All Components</source>
        <translation type="vanished">重新启动所有组件</translation>
    </message>
    <message>
        <source>Restart All GnuPG&apos;s Components</source>
        <translation type="vanished">重新启动所有 GnuPG 的组件</translation>
    </message>
    <message>
        <source>Restart all the GnuPG&apos;s components successfully</source>
        <translation type="vanished">成功重启所有 GnuPG 组件</translation>
    </message>
    <message>
        <source>Failed to restart all or one of the GnuPG&apos;s component(s)</source>
        <translation type="vanished">无法重新启动所有或其中一个 GnuPG 组件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowCommands.cpp" line="332"/>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="60"/>
        <source>New Text Editor</source>
        <translation>新建文本编辑器</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="75"/>
        <source>New File Panel</source>
        <translation>新建文件面板</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="81"/>
        <source>File...</source>
        <translation>文件...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="82"/>
        <source>Open a file in the file panel</source>
        <translation>在文件面板中打开文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="87"/>
        <source>Directory...</source>
        <translation>目录...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="88"/>
        <source>Open a directory in the file panel</source>
        <translation>在文件面板中打开目录</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowCommands.cpp" line="344"/>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="109"/>
        <source>Close Tab</source>
        <translation>关闭标签页</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowCommands.cpp" line="345"/>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="110"/>
        <source>Close the current tab</source>
        <translation>关闭当前标签页</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowCommands.cpp" line="367"/>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="254"/>
        <source>Encrypt &amp;&amp; Sign</source>
        <translation>加密 &amp;&amp; 签名</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowCommands.cpp" line="373"/>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="268"/>
        <source>Decrypt &amp;&amp; Verify</source>
        <translation>解密 &amp;&amp; 验证</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="345"/>
        <source>Open Module Controller</source>
        <translation>打开模块控制器</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="346"/>
        <source>Open Module Controller Dialog</source>
        <translation>打开模块控制器对话框</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="359"/>
        <source>About</source>
        <translation>关于</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="360"/>
        <source>Show the application&apos;s About box</source>
        <translation>显示应用程序的关于界面</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="370"/>
        <source>Open Wizard</source>
        <translation>打开向导</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="371"/>
        <source>Open the wizard</source>
        <translation>打开向导</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="382"/>
        <source>Append Public Key to Editor</source>
        <translation>将公钥附加到编辑器</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="383"/>
        <source>Append selected Keypair&apos;s Public Key to Editor</source>
        <translation>将选定的密钥对的公钥附加到编辑器</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="388"/>
        <source>Append Create DateTime to Editor</source>
        <translation>将创建日期时间附加到编辑器</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="389"/>
        <source>Append selected Key&apos;s creation date and time to Editor</source>
        <translation>将所选密钥的创建日期和时间附加到编辑器</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="394"/>
        <source>Append Expire DateTime to Editor</source>
        <translation>将过期日期时间附加到编辑器</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="395"/>
        <source>Append selected Key&apos;s expiration date and time to Editor</source>
        <translation>将所选密钥的到期日期和时间附加到编辑器</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="400"/>
        <source>Append Fingerprint to Editor</source>
        <translation>将指纹附加到编辑器</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="401"/>
        <source>Append selected Key&apos;s Fingerprint to Editor</source>
        <translation>将所选密钥的指纹附加到编辑器</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="406"/>
        <source>Copy Email</source>
        <translation>复制电子邮件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="407"/>
        <source>Copy selected Keypair&apos;s to clipboard</source>
        <translation>将选定的密钥对复制到剪贴板</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="412"/>
        <source>Copy Default UID</source>
        <translation>复制默认 UID</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="413"/>
        <source>Copy selected Keypair&apos;s default UID to clipboard</source>
        <translation>将所选密钥对的默认 UID 复制到剪贴板</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="418"/>
        <source>Copy Key ID</source>
        <translation>复制密钥 ID</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="419"/>
        <source>Copy selected Keypair&apos;s ID to clipboard</source>
        <translation>将所选密钥对的 ID 复制到剪贴板</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="424"/>
        <source>Show Key Details</source>
        <translation>显示密钥详情</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="425"/>
        <source>Show Details for this Key</source>
        <translation>显示此密钥的详细信息</translation>
    </message>
    <message>
        <source>Add To Favourite</source>
        <translation type="vanished">添加到收藏</translation>
    </message>
    <message>
        <source>Add this key to Favourite Table</source>
        <translation type="vanished">将此密钥添加到收藏夹表</translation>
    </message>
    <message>
        <source>Remove From Favourite</source>
        <translation type="vanished">从收藏夹中删除</translation>
    </message>
    <message>
        <source>Remove this key from Favourite Table</source>
        <translation type="vanished">从收藏夹表中删除此密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="430"/>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="431"/>
        <source>Set Owner Trust Level</source>
        <translation>设置所有者信任级别</translation>
    </message>
    <message>
        <source>Remove PGP Header</source>
        <translation type="vanished">删除 PGP 标头</translation>
    </message>
    <message>
        <source>Add PGP Header</source>
        <translation type="vanished">添加 PGP 标头</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="473"/>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="663"/>
        <source>Edit</source>
        <translation>编辑</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="504"/>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="638"/>
        <source>Keys</source>
        <translation>密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowCommands.cpp" line="385"/>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="507"/>
        <source>Import Key</source>
        <translation>导入密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="577"/>
        <source>View</source>
        <translation>查看</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="587"/>
        <source>Help</source>
        <translation>帮助</translation>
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
        <translation>打开新的文本编辑器</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="76"/>
        <source>Open a new file panel</source>
        <translation>打开新的文件面板</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="738"/>
        <source>Ready</source>
        <translation>准备好</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="742"/>
        <source>Key ToolBox</source>
        <translation>密钥工具箱</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="767"/>
        <source>Default</source>
        <translation>默认</translation>
    </message>
    <message>
        <source>Favourite</source>
        <translation type="vanished">收藏夹</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="775"/>
        <source>Key Group</source>
        <translation>密钥组</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="782"/>
        <source>Only Public Key</source>
        <translation>只有公钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="790"/>
        <source>Has Private Key</source>
        <translation>有私钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="300"/>
        <source>More than one of the selected files would be written to the same place, so one result would replace another:

%1

Process them separately.</source>
        <translation>所选文件中有多个将被写入同一位置，因此一个结果会替换另一个：

%1

请分别处理它们。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="310"/>
        <source>The folder &quot;%1&quot; already exists.

If the operation succeeds, it is replaced by the new folder, and the existing one is kept beside it as &quot;%2&quot;.
Do you want to continue?</source>
        <translation>文件夹 &quot;%1&quot; 已存在。

如果操作成功，它将被新文件夹替换，现有文件夹会以 &quot;%2&quot; 的名称保留在旁边。
您想要继续吗？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="858"/>
        <location filename="../../../../src/ui/main_window/MainWindowSlotFunction.cpp" line="687"/>
        <source>The tab the text came from was closed, or no longer holds a text document.</source>
        <translation>文本来源的标签页已关闭，或不再包含文本文档。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="1135"/>
        <source>Cannot read the data file &quot;%1&quot;: %2</source>
        <translation>无法读取数据文件 &quot;%1&quot;：%2</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="1137"/>
        <source>the path is not absolute</source>
        <translation>该路径不是绝对路径</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowCommands.cpp" line="314"/>
        <source>From the module %1.</source>
        <translation>来自模块 %1。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="114"/>
        <source>Close All Tabs</source>
        <translation>关闭所有标签页</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="115"/>
        <source>Close every tab</source>
        <translation>关闭每个标签页</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="470"/>
        <source>Show Open Tabs...</source>
        <translation>显示打开的标签页...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/main_window/MainWindowUI.cpp" line="471"/>
        <source>Search the open tabs and switch to one</source>
        <translation>搜索打开的标签页并切换到其中一个</translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/main_window/MainWindowGpgOperaFunction.cpp" line="1019"/>
        <source>Symmetric encryption of %n item(s) with one password</source>
        <translation>
            <numerusform>使用一个密码对 %n 个项目进行对称加密</numerusform>
        </translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::MetaListPanel</name>
    <message>
        <location filename="../../../../src/ui/widgets/MetaListPanel.cpp" line="81"/>
        <source>These come from the file&apos;s unencrypted header, which anyone holding the file can change.</source>
        <translation>这些来自文件的未加密头部，任何持有该文件的人都可以更改。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::ModuleCommandsPanel</name>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleDeveloperPanel.cpp" line="365"/>
        <source>Clear Log</source>
        <translation>清除日志</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleDeveloperPanel.cpp" line="344"/>
        <source>Filter commands...</source>
        <translation>筛选命令...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleDeveloperPanel.cpp" line="353"/>
        <source>Arguments as one JSON object; empty for none. Blobs cannot be given here.</source>
        <translation>参数作为单个 JSON 对象；留空表示无。此处不能提供 Blob。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleDeveloperPanel.cpp" line="357"/>
        <source>Invoke as Host</source>
        <translation>以 Host 身份调用</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleDeveloperPanel.cpp" line="359"/>
        <source>Runs the command with the Host&apos;s own authority, which no module has: capability checks do not apply.</source>
        <translation>以 Host 自身的权限运行命令，这是任何模块都不具备的：不适用能力检查。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleDeveloperPanel.cpp" line="446"/>
        <source>Arguments refused, %1</source>
        <translation>参数被拒绝，%1</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::ModuleControllerDialog</name>
    <message>
        <source>Module Information</source>
        <translation type="vanished">模组信息</translation>
    </message>
    <message>
        <source>Actions</source>
        <translation type="vanished">操作</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="124"/>
        <source>Show Modules Folder</source>
        <translation>显示模组文件夹</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="92"/>
        <source>Registered Modules</source>
        <translation>已注册模组</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="93"/>
        <source>Global Register Table</source>
        <translation>全局注册表</translation>
    </message>
    <message>
        <source>Debugger</source>
        <translation type="vanished">调试器</translation>
    </message>
    <message>
        <source>Tips: Module name front with &quot;*&quot; stands for integrated module.</source>
        <translation type="vanished">提示：模组名称前面带“*”表示集成模组。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="90"/>
        <source>Module Controller</source>
        <translation>模组管理器</translation>
    </message>
    <message>
        <source>Enable Auto Activate</source>
        <translation type="vanished">开启自动启用</translation>
    </message>
    <message>
        <source>BASIC INFO</source>
        <translation type="vanished">基本信息</translation>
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
        <translation>搜索模组...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="102"/>
        <source>All</source>
        <translation>全部</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="106"/>
        <source>Inactive</source>
        <translation>未启用</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="108"/>
        <source>Integrated</source>
        <translation>集成</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="110"/>
        <source>External</source>
        <translation>外部</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="112"/>
        <source>Not Loaded</source>
        <translation>未加载</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="116"/>
        <source>Select a module to see its details.</source>
        <translation>选择一个模组以查看其详细信息。</translation>
    </message>
    <message>
        <source>SDK Version</source>
        <translation type="vanished">SDK 版本</translation>
    </message>
    <message>
        <source>Qt ENV Version</source>
        <translation type="vanished">Qt 环境版本</translation>
    </message>
    <message>
        <source>Hash</source>
        <translation type="vanished">哈希</translation>
    </message>
    <message>
        <source>Path</source>
        <translation type="vanished">路径</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="118"/>
        <source>Listening Events</source>
        <translation>监听事件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="120"/>
        <source>Activate on Start</source>
        <translation>启动时启用</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="122"/>
        <source>Activate this module automatically when GpgFrontend starts.</source>
        <translation>当 GpgFrontend 启动时自动启用此模组。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="123"/>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="129"/>
        <source>Refresh</source>
        <translation>刷新</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="126"/>
        <source>Search keys and values...</source>
        <translation>搜索键和值...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="127"/>
        <source>Expand All</source>
        <translation>全部展开</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="128"/>
        <source>Collapse All</source>
        <translation>全部折叠</translation>
    </message>
    <message>
        <source>Trigger Event</source>
        <translation type="vanished">触发事件</translation>
    </message>
    <message>
        <source>Upsert GRT Value</source>
        <translation type="vanished">更新或插入 GRT 值</translation>
    </message>
    <message>
        <source>%1 modules · %2 active</source>
        <translation type="vanished">%1 个模块 · %2 个活跃</translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="138"/>
        <source>%n module(s)</source>
        <translation>
            <numerusform>%n 个模块</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="140"/>
        <source>%n active</source>
        <translation>
            <numerusform>%n 个活跃</numerusform>
        </translation>
    </message>
    <message>
        <source>Please provide an Event ID</source>
        <translation type="vanished">请提供事件 ID</translation>
    </message>
    <message>
        <source>Namespace</source>
        <translation type="vanished">命名空间</translation>
    </message>
    <message>
        <source>Key</source>
        <translation type="vanished">密钥</translation>
    </message>
    <message>
        <source>Value</source>
        <translation type="vanished">值</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="214"/>
        <source>Modules are disabled. Change Module Discovery in Settings &gt; General to use them.</source>
        <translation>模块加载已禁用。请在“设置 &gt; 通用”中启用它以使用模块。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="219"/>
        <source>Only integrated modules are loaded. To also load modules you have added, change Module Discovery in Settings &gt; General.</source>
        <translation>仅加载内置模块。要从 mods 目录加载外部模块，请在“设置 &gt; 通用”中更改模块加载策略。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="243"/>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="392"/>
        <source>Trust This Publisher Key...</source>
        <translation>信任此发布者密钥...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="244"/>
        <source>Enable This Module</source>
        <translation>启用此模块</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="263"/>
        <source>Trust This Publisher Key?</source>
        <translation>信任此发布者密钥？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="264"/>
        <source>&lt;p&gt;Modules signed by this publisher key will be offered for you to enable, one at a time. Trusting it does not enable anything by itself.&lt;/p&gt;&lt;p&gt;&lt;b&gt;Publisher key fingerprint&lt;/b&gt;&lt;br/&gt;&lt;code&gt;%1&lt;/code&gt;&lt;/p&gt;&lt;p&gt;The key is the publisher&apos;s identity. Any name or website a module shows is only its own claim. A module signed with a different key will ask you again.&lt;/p&gt;&lt;p&gt;Only continue if you obtained this fingerprint from the module&apos;s author through a channel you trust.&lt;/p&gt;</source>
        <translation>&lt;p&gt;由该发布者密钥签名的模块将逐个提示您启用。仅信任该密钥本身不会启用任何内容。&lt;/p&gt;&lt;p&gt;&lt;b&gt;发布者密钥指纹&lt;/b&gt;&lt;br/&gt;&lt;code&gt;%1&lt;/code&gt;&lt;/p&gt;&lt;p&gt;该密钥是发布者的身份标识。模块显示的任何名称或网站都只是其自身的声明。使用不同密钥签名的模块将再次询问您。&lt;/p&gt;&lt;p&gt;请仅当您通过可信渠道从模块作者处获得此指纹时，才继续操作。&lt;/p&gt;</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="277"/>
        <source>&lt;p&gt;A module you enable runs inside GpgFrontend and can do anything GpgFrontend can. The capabilities it lists are what it asked for, not a limit.&lt;/p&gt;</source>
        <translation>&lt;p&gt;您启用的模块在 GpgFrontend 中运行，可以执行 GpgFrontend 能执行的任何操作。其列出的功能仅是它申请的权限，并非其能力上限。&lt;/p&gt;</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="285"/>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="302"/>
        <source>Not Saved</source>
        <translation>未保存</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="286"/>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="303"/>
        <source>That decision could not be saved, so nothing has changed.</source>
        <translation>无法保存该决定，因此未发生任何更改。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="311"/>
        <source>Enabled</source>
        <translation>已启用</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="312"/>
        <source>This module will be loaded the next time GpgFrontend starts.</source>
        <translation>此模块将在 GpgFrontend 下次启动时加载。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="346"/>
        <source>Needs Approval</source>
        <translation>需要批准</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="346"/>
        <source>Refused</source>
        <translation>已拒绝</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="354"/>
        <source>Status</source>
        <translation>状态</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="355"/>
        <source>Waiting for you</source>
        <translation>等待您</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="356"/>
        <source>Not loaded</source>
        <translation>未加载</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="359"/>
        <source>Identifier</source>
        <translation>标识符</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="361"/>
        <source>Descriptor</source>
        <translation>描述符</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="369"/>
        <source>Publisher key</source>
        <translation>发布者密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="371"/>
        <source>You have trusted this publisher key.</source>
        <translation>您已信任此发布者密钥。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="372"/>
        <source>You have not trusted this publisher key. Before trusting it, compare its fingerprint with the one the publisher published.</source>
        <translation>您尚未信任此发布者密钥。信任之前，请将其指纹与发布者公布的指纹进行比对。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="391"/>
        <source>Publisher Key Trusted</source>
        <translation>发布者密钥已信任</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="445"/>
        <source>● Active</source>
        <translation>● 活跃</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="445"/>
        <source>○ Inactive</source>
        <translation>○ 非活跃</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="449"/>
        <source>Auto Start</source>
        <translation>自动启动</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="454"/>
        <source>by %1</source>
        <translation>由 %1</translation>
    </message>
    <message>
        <source>N/A</source>
        <translation type="vanished">不适用</translation>
    </message>
    <message>
        <source>N/A (integrated)</source>
        <translation type="vanished">不适用（内置）</translation>
    </message>
    <message>
        <source>Click to open the containing folder</source>
        <translation type="vanished">点击打开所在文件夹</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="472"/>
        <source>Listening Events (%1)</source>
        <translation>监听事件 (%1)</translation>
    </message>
    <message>
        <source>Auto Activate</source>
        <translation type="vanished">自动启用</translation>
    </message>
    <message>
        <source>True</source>
        <translation type="vanished">开</translation>
    </message>
    <message>
        <source>False</source>
        <translation type="vanished">关</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="104"/>
        <source>Active</source>
        <translation>启用</translation>
    </message>
    <message>
        <source>METADATA</source>
        <translation type="vanished">元数据</translation>
    </message>
    <message>
        <source>Listening Event</source>
        <translation type="vanished">监听事件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="474"/>
        <source>Deactivate</source>
        <translation>停用</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleControllerDialog.cpp" line="475"/>
        <source>Activate</source>
        <translation>激活</translation>
    </message>
    <message>
        <source>Disable Auto Activate</source>
        <translation type="vanished">禁用自动激活</translation>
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
        <translation>模块状态</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::ModuleEventsPanel</name>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleDeveloperPanel.cpp" line="189"/>
        <source>One key=value per line</source>
        <translation>每行一个 key=value</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleDeveloperPanel.cpp" line="192"/>
        <source>Fire</source>
        <translation>触发</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleDeveloperPanel.cpp" line="196"/>
        <source>Clear Log</source>
        <translation>清除日志</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleDeveloperPanel.cpp" line="199"/>
        <source>Event</source>
        <translation>事件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleDeveloperPanel.cpp" line="201"/>
        <source>Listeners</source>
        <translation>监听器</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleDeveloperPanel.cpp" line="202"/>
        <source>Parameters</source>
        <translation>参数</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleDeveloperPanel.cpp" line="235"/>
        <source>Not an event this build fires.</source>
        <translation>此构建不会触发该事件。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleDeveloperPanel.cpp" line="247"/>
        <source>No active module listens to it.</source>
        <translation>没有活动模块监听它。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleDeveloperPanel.cpp" line="256"/>
        <source>Parameters refused, %1</source>
        <translation>参数被拒绝：%1</translation>
    </message>
    <message numerus="yes">
        <location filename="../../../../src/ui/dialog/controller/ModuleDeveloperPanel.cpp" line="261"/>
        <source>Fired %1 to %n listener(s)</source>
        <translation>
            <numerusform>已向 %n 个监听器触发 %1</numerusform>
        </translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::ModuleItemDelegate</name>
    <message>
        <location filename="../../../../src/ui/widgets/ModuleListView.cpp" line="168"/>
        <source>Needs Approval</source>
        <translation>需要批准</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/ModuleListView.cpp" line="168"/>
        <source>Refused</source>
        <translation>已拒绝</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/ModuleListView.cpp" line="181"/>
        <source>Integrated</source>
        <translation>集成</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/ModuleListView.cpp" line="181"/>
        <source>External</source>
        <translation>外部</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/ModuleListView.cpp" line="196"/>
        <source>Signed</source>
        <translation>已签名</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/ModuleListView.cpp" line="196"/>
        <source>Unsigned</source>
        <translation>未签名</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/ModuleListView.cpp" line="203"/>
        <source>Auto</source>
        <translation>自动</translation>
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
        <translation>模块</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleDeveloperPanel.cpp" line="283"/>
        <source>State</source>
        <translation>状态</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleDeveloperPanel.cpp" line="283"/>
        <source>Origin</source>
        <translation>来源</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleDeveloperPanel.cpp" line="283"/>
        <source>Entry Gate</source>
        <translation>入口门</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleDeveloperPanel.cpp" line="284"/>
        <source>Listening</source>
        <translation>监听中</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleDeveloperPanel.cpp" line="284"/>
        <source>Answers Owed</source>
        <translation>待应答</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleDeveloperPanel.cpp" line="284"/>
        <source>Calls</source>
        <translation>调用</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleDeveloperPanel.cpp" line="285"/>
        <source>Widgets</source>
        <translation>控件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleDeveloperPanel.cpp" line="291"/>
        <source>Refresh</source>
        <translation>刷新</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleDeveloperPanel.cpp" line="294"/>
        <source>Read-only. Activate and deactivate on the first tab.</source>
        <translation>只读。在第一个标签页中启用或禁用。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleDeveloperPanel.cpp" line="326"/>
        <source>Integrated</source>
        <translation>集成</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleDeveloperPanel.cpp" line="326"/>
        <source>External</source>
        <translation>外部</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleDeveloperPanel.cpp" line="328"/>
        <source>Closed</source>
        <translation>已关闭</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleDeveloperPanel.cpp" line="328"/>
        <source>Open</source>
        <translation>已打开</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::MoveKeyToCardPicker</name>
    <message>
        <location filename="../../../../src/ui/dialog/MoveKeyToCardPicker.cpp" line="126"/>
        <source>Select Key to Move to Card</source>
        <translation>选择要移动到卡的密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/MoveKeyToCardPicker.cpp" line="131"/>
        <source>Choose a Key or Subkey to Move</source>
        <translation>选择要移动的密钥或子密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/MoveKeyToCardPicker.cpp" line="137"/>
        <source>Select the single private key or subkey to move onto the smart card. Expand a key to choose a particular subkey. Only parts that can be stored on a card are selectable.</source>
        <translation>选择单个要移动到智能卡的私钥或子密钥。展开密钥以选择特定子密钥。只有可以存储在卡上的部分才可选择。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/MoveKeyToCardPicker.cpp" line="151"/>
        <source>Database</source>
        <translation>数据库</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/MoveKeyToCardPicker.cpp" line="188"/>
        <source>Confirm</source>
        <translation>确认</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/MoveKeyToCardPicker.cpp" line="191"/>
        <source>Cancel</source>
        <translation>取消</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/MoveKeyToCardPicker.cpp" line="196"/>
        <source>Select One Key</source>
        <translation>选择一个密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/MoveKeyToCardPicker.cpp" line="197"/>
        <source>Please select exactly one key or subkey to move to the card.</source>
        <translation>请准确选择一个要移动到卡的密钥或子密钥。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::NetworkTab</name>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsNetwork.cpp" line="66"/>
        <source>Proxy</source>
        <translation>代理</translation>
    </message>
    <message>
        <source>Network Ability</source>
        <translation type="vanished">网络能力</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsNetwork.cpp" line="67"/>
        <source>Operations</source>
        <translation>操作</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsNetwork.cpp" line="69"/>
        <source>Enable Proxy</source>
        <translation>启用代理</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsNetwork.cpp" line="70"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsNetwork.cpp" line="73"/>
        <source>Port</source>
        <translation>端口</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsNetwork.cpp" line="72"/>
        <source>Host Address</source>
        <translation>主机地址</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsNetwork.cpp" line="74"/>
        <source>Proxy Type</source>
        <translation>代理类型</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsNetwork.cpp" line="75"/>
        <source>Username</source>
        <translation>用户名</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsNetwork.cpp" line="76"/>
        <source>Password</source>
        <translation>密码</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsNetwork.cpp" line="79"/>
        <source>Apply Proxy Settings and Check Proxy Connection</source>
        <translation>应用代理设置并检查代理连接</translation>
    </message>
    <message>
        <source>Automatically fetch key publish status from key server.</source>
        <translation type="vanished">自动从密钥服务器获取密钥发布状态。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsNetwork.cpp" line="133"/>
        <source>Test Server Url Accessibility</source>
        <translation>测试服务器 URL 连通性</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsNetwork.cpp" line="134"/>
        <source>Server Url</source>
        <translation>服务器 URL</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsNetwork.cpp" line="144"/>
        <source>Success</source>
        <translation>成功</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsNetwork.cpp" line="145"/>
        <source>Successfully connect to the target server through the proxy server.</source>
        <translation>连接目标服务器成功（通过代理）。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsNetwork.cpp" line="149"/>
        <source>Failed</source>
        <translation>失败</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsNetwork.cpp" line="150"/>
        <source>Unable to connect to the target server through the proxy server. Proxy settings may be invalid.</source>
        <translation>无法通过代理服务器连接到目标服务器。代理设置可能错误。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsNetwork.cpp" line="160"/>
        <source>Test Proxy Server Connection...</source>
        <translation>测试代理服务器连接...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsNetwork.cpp" line="161"/>
        <source>Is using your proxy settings to access the url. Note that this test operation will apply your proxy settings to the entire software.</source>
        <translation>正在使用您的代理设置访问 url。请注意，此测试操作会将您的代理设置应用于整个软件。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::OpenTabsPopup</name>
    <message>
        <location filename="../../../../src/ui/widgets/OpenTabsPopup.cpp" line="170"/>
        <source>Search open tabs</source>
        <translation>搜索打开的标签页</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/OpenTabsPopup.cpp" line="183"/>
        <source>No open tabs match</source>
        <translation>没有匹配的已打开标签页</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::PassphraseDialog</name>
    <message>
        <location filename="../../../../src/ui/dialog/PassphraseDialog.cpp" line="39"/>
        <source>Passphrase Required</source>
        <translation>需要口令</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/PassphraseDialog.cpp" line="48"/>
        <source>Enter Passphrase</source>
        <translation>输入口令</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/PassphraseDialog.cpp" line="55"/>
        <source>Please enter the passphrase required for the current operation.</source>
        <translation>请输入当前操作所需的口令。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/PassphraseDialog.cpp" line="90"/>
        <source>Passphrase info: %1</source>
        <translation>口令信息: %1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/PassphraseDialog.cpp" line="277"/>
        <source>Empty Passphrase</source>
        <translation>口令为空</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/PassphraseDialog.cpp" line="278"/>
        <source>Passphrase cannot be empty. Please enter a valid passphrase.</source>
        <translation>口令不能为空。请输入有效的口令。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/PassphraseDialog.cpp" line="287"/>
        <source>Passphrase Mismatch</source>
        <translation>口令不匹配</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/PassphraseDialog.cpp" line="288"/>
        <source>The two passphrases do not match. Please enter them again.</source>
        <translation>两个口令不匹配。请重新输入。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/PassphraseDialog.cpp" line="117"/>
        <source>Enter your passphrase here</source>
        <translation>在此输入您的口令</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/PassphraseDialog.cpp" line="64"/>
        <source>Incorrect Passphrase</source>
        <translation>口令错误</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/PassphraseDialog.cpp" line="67"/>
        <source>The passphrase you entered was incorrect. Please try again.</source>
        <translation>您输入的口令不正确。请重试。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/PassphraseDialog.cpp" line="94"/>
        <source>This passphrase will be used to set a new password.</source>
        <translation>此口令将用于设置新密码。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/PassphraseDialog.cpp" line="99"/>
        <source>Key ID: %1</source>
        <translation>密钥 ID: %1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/PassphraseDialog.cpp" line="100"/>
        <source>Key UID: %1</source>
        <translation>密钥 UID: %1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/PassphraseDialog.cpp" line="124"/>
        <source>Enter your passphrase again</source>
        <translation>再次输入您的口令</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/PassphraseDialog.cpp" line="134"/>
        <source>Show</source>
        <translation>显示</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/PassphraseDialog.cpp" line="154"/>
        <source>Passphrase:</source>
        <translation>口令:</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/PassphraseDialog.cpp" line="174"/>
        <source>Strength:</source>
        <translation>强度:</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/PassphraseDialog.cpp" line="182"/>
        <source>Confirm:</source>
        <translation>确认:</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/PassphraseDialog.cpp" line="195"/>
        <source>OK</source>
        <translation>确定</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/PassphraseDialog.cpp" line="317"/>
        <source>Closing in %1:%2</source>
        <translation>将在 %1:%2 后关闭</translation>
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
        <translation>编辑器中的字符数。</translation>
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
        <translation>行尾样式。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/PlainTextEditorPage.cpp" line="152"/>
        <source>Text encoding.</source>
        <translation>文本编码。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/PlainTextEditorPage.cpp" line="161"/>
        <source>SHA-256 checksum of editor content.</source>
        <translation>编辑器内容的 SHA-256 校验和。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/PlainTextEditorPage.cpp" line="232"/>
        <source>Ln %1, Col %2 · %3 chars%4</source>
        <translation>Ln %1, Col %2 · %3 字符%4</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/PlainTextEditorPage.cpp" line="238"/>
        <source>CRLF</source>
        <translation>CRLF</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/PlainTextEditorPage.cpp" line="244"/>
        <source>The document has unsaved changes.</source>
        <translation>文档有未保存的更改。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/PlainTextEditorPage.cpp" line="245"/>
        <source>The document is unchanged.</source>
        <translation>文档未更改。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/PlainTextEditorPage.cpp" line="533"/>
        <source>Loading... %1 KB</source>
        <translation>正在加载... %1 KB</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/PlainTextEditorPage.cpp" line="895"/>
        <source>Message</source>
        <translation>消息</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/PlainTextEditorPage.cpp" line="896"/>
        <source>Raw Source</source>
        <translation>原始源</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/PlainTextEditorPage.cpp" line="975"/>
        <source>Protected Document</source>
        <translation>受保护的文档</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/PlainTextEditorPage.cpp" line="1001"/>
        <source>Stop Editing</source>
        <translation>停止编辑</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/PlainTextEditorPage.cpp" line="1002"/>
        <source>Edit Raw Source</source>
        <translation>编辑原始源</translation>
    </message>
    <message>
        <source>You are editing the raw source. What you type here is the document.</source>
        <translation type="vanished">您正在编辑原始源。您在这里输入的内容就是文档。</translation>
    </message>
    <message>
        <source>Read-only. Unlock to edit the source.</source>
        <translation type="vanished">只读。解锁以编辑源。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/PlainTextEditorPage.cpp" line="1060"/>
        <source>Text Direction</source>
        <translation>文本方向</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/PlainTextEditorPage.cpp" line="1067"/>
        <source>Automatic</source>
        <translation>自动</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/PlainTextEditorPage.cpp" line="1068"/>
        <source>Left-to-Right</source>
        <translation>从左到右</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/PlainTextEditorPage.cpp" line="1069"/>
        <source>Right-to-Left</source>
        <translation>从右到左</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/PlainTextEditorPage.cpp" line="1083"/>
        <source>Which way the text runs. Automatic gives every line the direction of its own first letter.</source>
        <translation>文本的流向。自动模式使每一行按其第一个字符的方向排列。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/PlainTextEditorPage.cpp" line="94"/>
        <location filename="../../../../src/ui/widgets/PlainTextEditorPage.cpp" line="142"/>
        <location filename="../../../../src/ui/widgets/PlainTextEditorPage.cpp" line="210"/>
        <location filename="../../../../src/ui/widgets/PlainTextEditorPage.cpp" line="447"/>
        <source>Loading...</source>
        <translation>正在加载...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/PlainTextEditorPage.cpp" line="144"/>
        <source>Ln 1, Col 1 · 0 chars</source>
        <translation>Ln 1, Col 1 · 0 字符</translation>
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
        <translation>新建配置文件</translation>
    </message>
    <message>
        <source>Its own keys and settings, opened in a window of its own.</source>
        <translation type="vanished">拥有独立的密钥和设置，在独立窗口中打开。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileCreateDialog.cpp" line="62"/>
        <source>Create Profile</source>
        <translation>创建配置文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileCreateDialog.cpp" line="94"/>
        <source>Give the new profile a name. It is shown in the profile list and the status bar, and you can change it later.</source>
        <translation>为新配置文件命名。名称会显示在配置文件列表和状态栏中，稍后可更改。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileCreateDialog.cpp" line="99"/>
        <source>for example: Work</source>
        <translation>例如：工作</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileCreateDialog.cpp" line="110"/>
        <source>Choose where this profile&apos;s built-in key database lives.</source>
        <translation>选择此配置文件内置密钥数据库的存放位置。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileCreateDialog.cpp" line="144"/>
        <source>You can add more key databases later in Settings, under Key Databases.</source>
        <translation>稍后可在“设置”中的“密钥数据库”下添加更多密钥数据库。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileCreateDialog.cpp" line="155"/>
        <source>Choose which of this window&apos;s settings the new profile starts with.</source>
        <translation>选择新配置文件初始采用此窗口的哪些设置。</translation>
    </message>
    <message>
        <source>Shown in the profile list and the status bar. You can change it later.</source>
        <translation type="vanished">显示在配置文件列表和状态栏中。稍后可更改。</translation>
    </message>
    <message>
        <source>Name</source>
        <translation type="vanished">名称</translation>
    </message>
    <message>
        <source>Keys live inside this profile and can be exported with it as one file.</source>
        <translation type="vanished">密钥位于此配置文件中，可随配置文件导出为单个文件。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileCreateDialog.cpp" line="124"/>
        <source>Recommended</source>
        <translation>推荐</translation>
    </message>
    <message>
        <source>Your existing keys, shared with the system. Not carried in a profile file.</source>
        <translation type="vanished">您现有的密钥，与系统共享。不会包含在配置文件内。</translation>
    </message>
    <message>
        <source>Keys</source>
        <translation type="vanished">密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileCreateDialog.cpp" line="162"/>
        <source>Start with this window&apos;s settings</source>
        <translation>沿用此窗口的设置</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileCreateDialog.cpp" line="224"/>
        <source>Never copied: keys, key databases, the workspace folder, key protection and proxy credentials.</source>
        <translation>从不复制：密钥、密钥数据库、工作区文件夹、密钥保护和代理凭据。</translation>
    </message>
    <message>
        <source>Settings</source>
        <translation type="vanished">设置</translation>
    </message>
    <message>
        <source>Start with an empty keyring</source>
        <translation type="vanished">从空密钥环开始</translation>
    </message>
    <message>
        <source>Keys live inside this profile. It stays separate from everything else and can be exported as a single file. It opens with no keys, so you will import or create them here.</source>
        <translation type="vanished">密钥位于此配置文件中。它与其他所有内容保持分离，并可导出为单个文件。初始无密钥，您需要在此导入或创建。</translation>
    </message>
    <message>
        <source>Use the system GnuPG keyring</source>
        <translation type="vanished">使用系统 GnuPG 密钥环</translation>
    </message>
    <message>
        <source>The same keys you already have. They are shared with the rest of the system, so they are not really separate and cannot be carried inside a profile file.</source>
        <translation type="vanished">与您已有的密钥相同。它们与系统其他部分共享，因此并非真正独立，也无法包含在配置文件中。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::ProfileExportDialog</name>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileExportDialog.cpp" line="55"/>
        <source>Export backup</source>
        <translation>导出备份</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileExportDialog.cpp" line="64"/>
        <location filename="../../../../src/ui/dialog/profile/ProfileExportDialog.cpp" line="286"/>
        <source>Export Profile</source>
        <translation>导出配置文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileExportDialog.cpp" line="95"/>
        <source>Check what the backup file will contain.</source>
        <translation>检查备份文件将包含的内容。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileExportDialog.cpp" line="132"/>
        <source>Choose a passphrase to encrypt the backup. It cannot be recovered, so keep it somewhere safe.</source>
        <translation>选择用于加密备份的口令。口令无法恢复，请妥善保管。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileExportDialog.cpp" line="189"/>
        <source>Check the summary, then choose where to save the file.</source>
        <translation>检查摘要，然后选择文件的保存位置。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileExportDialog.cpp" line="205"/>
        <source>No location chosen yet</source>
        <translation>尚未选择位置</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileExportDialog.cpp" line="213"/>
        <source>Choose where to save the file</source>
        <translation>选择文件的保存位置</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileExportDialog.cpp" line="217"/>
        <source>Browse...</source>
        <translation>浏览...</translation>
    </message>
    <message>
        <source>&quot;%1&quot; is written into a single file you can copy to another computer and import there.</source>
        <translation type="vanished">“%1”将写入单个文件，您可以将其复制到另一台计算机并在那里导入。</translation>
    </message>
    <message>
        <source>— choose a file —</source>
        <translation type="vanished">— 选择文件 —</translation>
    </message>
    <message>
        <source>No file chosen yet.</source>
        <translation type="vanished">尚未选择文件。</translation>
    </message>
    <message>
        <source>Choose...</source>
        <translation type="vanished">选择...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileExportDialog.cpp" line="200"/>
        <source>Save to</source>
        <translation>保存到</translation>
    </message>
    <message>
        <source>The file cannot be opened without this passphrase, and it cannot be recovered.</source>
        <translation type="vanished">没有此口令，无法打开该文件，也无法恢复。</translation>
    </message>
    <message>
        <source>Export &quot;%1&quot;</source>
        <translation type="vanished">导出“%1”</translation>
    </message>
    <message>
        <source>Everything below is written into a single file you can copy to another computer and import there.</source>
        <translation type="vanished">以下所有内容将写入单个文件，您可以将其复制到另一台计算机并在那里导入。</translation>
    </message>
    <message>
        <source>Total</source>
        <translation type="vanished">总计</translation>
    </message>
    <message>
        <source>What goes in</source>
        <translation type="vanished">包含内容</translation>
    </message>
    <message>
        <source>The file cannot be opened without this passphrase, and there is no way to recover it. This computer&apos;s keychain is not used: the file has to open on another computer.</source>
        <translation type="vanished">没有此口令无法打开该文件，且无法恢复。不会使用此计算机的钥匙链：该文件必须在另一台计算机上打开。</translation>
    </message>
    <message>
        <source>XChaCha20-Poly1305, with a key derived from your passphrase using Argon2id.</source>
        <translation type="vanished">XChaCha20-Poly1305，密钥由您的口令通过 Argon2id 派生。</translation>
    </message>
    <message>
        <source>%1 free</source>
        <translation type="vanished">可用 %1</translation>
    </message>
    <message>
        <source>Choose where to save the file to continue.</source>
        <translation type="vanished">选择保存文件的位置以继续。</translation>
    </message>
    <message>
        <source>Include my workspace files (%1)</source>
        <translation type="vanished">包含我的工作区文件（%1）</translation>
    </message>
    <message>
        <source>Protection</source>
        <translation type="vanished">保护</translation>
    </message>
    <message>
        <source>Protect with a passphrase</source>
        <translation type="vanished">使用口令保护</translation>
    </message>
    <message>
        <source>Passphrase</source>
        <translation type="vanished">口令</translation>
    </message>
    <message>
        <source>Repeat</source>
        <translation type="vanished">重复</translation>
    </message>
    <message>
        <source>No protection</source>
        <translation type="vanished">无保护</translation>
    </message>
    <message>
        <source>Export</source>
        <translation type="vanished">导出</translation>
    </message>
    <message>
        <source>Settings</source>
        <translation type="vanished">设置</translation>
    </message>
    <message>
        <source>Saved state, key groups and categories</source>
        <translation type="vanished">保存的状态、密钥组和分类</translation>
    </message>
    <message>
        <source>Keys stored inside this profile</source>
        <translation type="vanished">此配置文件中存储的密钥</translation>
    </message>
    <message>
        <source>Logs and modules are never included. Keys kept outside this profile, such as the system GnuPG keyring, stay where they are.</source>
        <translation type="vanished">日志和模块从不包含在内。此配置文件之外的密钥（例如系统 GnuPG 密钥环中的密钥）将保留在原位。</translation>
    </message>
    <message>
        <source>The file cannot be opened without this passphrase, and there is no way to recover it. Keys wrapped by this computer&apos;s keychain are not used: the file has to open on another computer.</source>
        <translation type="vanished">没有此口令无法打开文件，且无法恢复。此计算机钥匙链包裹的密钥不会被使用：文件必须在另一台计算机上打开。</translation>
    </message>
    <message>
        <source>The two entries do not match.</source>
        <translation type="vanished">两个输入项不匹配。</translation>
    </message>
    <message>
        <source>Anyone who gets this file can read your keys and everything in the profile, and can change it before you import it.</source>
        <translation type="vanished">任何获取此文件的人都可以读取您的密钥及配置文件中的所有内容，并可在您导入之前对其进行修改。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::ProfileManagerDialog</name>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileManagerDialog.cpp" line="90"/>
        <location filename="../../../../src/ui/dialog/profile/ProfileManagerDialog.cpp" line="107"/>
        <source>Profiles On This Computer</source>
        <translation>此计算机上的配置文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileManagerDialog.cpp" line="108"/>
        <source>The profiles kept on this computer. Each one has its own settings, keys and saved state. Opening one starts a new window; this window stays exactly as it is.</source>
        <translation>此计算机上保存的配置文件。每个配置文件都有自己的设置、密钥和保存状态。打开一个配置文件将启动一个新窗口；此窗口保持原样不变。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileManagerDialog.cpp" line="116"/>
        <source>Name</source>
        <translation>名称</translation>
    </message>
    <message>
        <source>Folder</source>
        <translation type="vanished">文件夹</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileManagerDialog.cpp" line="116"/>
        <source>Type</source>
        <translation>类型</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileManagerDialog.cpp" line="116"/>
        <source>Last Opened</source>
        <translation>上次打开</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileManagerDialog.cpp" line="116"/>
        <source>Status</source>
        <translation>状态</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileManagerDialog.cpp" line="139"/>
        <location filename="../../../../src/ui/dialog/profile/ProfileManagerDialog.cpp" line="186"/>
        <source>Open</source>
        <translation>打开</translation>
    </message>
    <message>
        <source>New...</source>
        <translation type="vanished">新建...</translation>
    </message>
    <message>
        <source>New Temporary</source>
        <translation type="vanished">新建临时配置文件</translation>
    </message>
    <message>
        <source>Import...</source>
        <translation type="vanished">导入...</translation>
    </message>
    <message>
        <source>Delete</source>
        <translation type="vanished">删除</translation>
    </message>
    <message>
        <source>Open Folder</source>
        <translation type="vanished">打开文件夹</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileManagerDialog.cpp" line="140"/>
        <source>Open the selected profile in a new window</source>
        <translation>在新窗口中打开选中的配置文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileManagerDialog.cpp" line="141"/>
        <source>Show in Folder</source>
        <translation>在文件夹中显示</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileManagerDialog.cpp" line="144"/>
        <source>Delete...</source>
        <translation>删除...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileManagerDialog.cpp" line="162"/>
        <source>New Profile...</source>
        <translation>新建配置文件...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileManagerDialog.cpp" line="163"/>
        <source>Start an empty profile on this computer</source>
        <translation>在此计算机上启动一个空白配置文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileManagerDialog.cpp" line="164"/>
        <source>New Temporary Profile</source>
        <translation>新建临时配置文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileManagerDialog.cpp" line="166"/>
        <source>Start an empty, throwaway profile in a new window. Everything in it is destroyed when that window closes.</source>
        <translation>在新窗口中启动一个空的临时配置文件。该窗口关闭时，其中的所有内容都会被销毁。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileManagerDialog.cpp" line="169"/>
        <source>Import Profile File...</source>
        <translation>导入配置文件...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileManagerDialog.cpp" line="174"/>
        <source>Copy a profile file into a new profile kept on this computer. The file is not used again afterwards.</source>
        <translation>复制配置文件文件到此计算机上的一个新配置文件中。之后不再使用该文件。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileManagerDialog.cpp" line="146"/>
        <source>Remove the selected profile and everything in it, permanently</source>
        <translation>永久删除选中的配置文件及其所有内容</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileManagerDialog.cpp" line="143"/>
        <source>Show the selected profile&apos;s folder in the file manager</source>
        <translation>在文件管理器中显示所选配置文件的文件夹</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileManagerDialog.cpp" line="177"/>
        <source>New</source>
        <translation>新建</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileManagerDialog.cpp" line="183"/>
        <source>More actions for the selected profile</source>
        <translation>所选配置文件的更多操作</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileManagerDialog.cpp" line="189"/>
        <source>Close</source>
        <translation>关闭</translation>
    </message>
    <message>
        <source>%1  (open)</source>
        <translation type="vanished">%1 (已打开)</translation>
    </message>
    <message>
        <source>This window</source>
        <translation type="vanished">此窗口</translation>
    </message>
    <message>
        <source>Not created yet</source>
        <translation type="vanished">尚未创建</translation>
    </message>
    <message>
        <source>Open in another window</source>
        <translation type="vanished">在另一个窗口中打开</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileManagerDialog.cpp" line="324"/>
        <source>Cannot Open Profile</source>
        <translation>无法打开配置文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileManagerDialog.cpp" line="340"/>
        <location filename="../../../../src/ui/dialog/profile/ProfileManagerDialog.cpp" line="349"/>
        <source>Delete Profile</source>
        <translation>删除配置文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileManagerDialog.cpp" line="341"/>
        <source>Delete &quot;%1&quot;?</source>
        <translation>删除“%1”？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileManagerDialog.cpp" line="342"/>
        <source>Its keys, settings and saved state are removed from this computer permanently.</source>
        <translation>它的密钥、设置和已保存状态将从这台计算机上永久删除。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileManagerDialog.cpp" line="350"/>
        <source>This cannot be undone. Anything stored only in &quot;%1&quot; will be lost.</source>
        <translation>此操作无法撤销。仅存储在“%1”中的一切数据都将丢失。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileManagerDialog.cpp" line="359"/>
        <source>Profile Is Open</source>
        <translation>配置文件已打开</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileManagerDialog.cpp" line="360"/>
        <source>&quot;%1&quot; is open in another window. Close it first.</source>
        <translation>“%1”已在另一个窗口中打开。请先关闭它。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileManagerDialog.cpp" line="378"/>
        <source>Cannot Delete Profile</source>
        <translation>无法删除配置文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileManagerDialog.cpp" line="379"/>
        <source>The profile folder could not be removed:</source>
        <translation>无法删除配置文件文件夹：</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::QuitDialog</name>
    <message>
        <location filename="../../../../src/ui/dialog/QuitDialog.cpp" line="35"/>
        <source>Unsaved Files</source>
        <translation>未保存的文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/QuitDialog.cpp" line="82"/>
        <source>%1 files contain unsaved information.&lt;br/&gt;Save the changes before closing?</source>
        <translation>%1 个文件包含未保存的信息。&lt;br/&gt;要在关闭前保存更改吗？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/QuitDialog.cpp" line="96"/>
        <source>Check the files you want to save:</source>
        <translation>检查您要保存的文件：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/QuitDialog.cpp" line="98"/>
        <source>Note</source>
        <translation>笔记</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/QuitDialog.cpp" line="99"/>
        <source>If you don&apos;t save these files, all changes are lost.</source>
        <translation>如果您不保存这些文件，所有更改都将丢失。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::RecipientConfirm</name>
    <message numerus="yes">
        <location filename="../../../../src/ui/main_window/RecipientConfirm.cpp" line="60"/>
        <source>Key group, %n key(s)</source>
        <translation>
            <numerusform>密钥组，%n 个密钥</numerusform>
        </translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::RevocationOptionsDialog</name>
    <message>
        <location filename="../../../../src/ui/dialog/RevocationOptionsDialog.cpp" line="42"/>
        <source>Revocation Reason (Code)</source>
        <translation>撤销原因（代码）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/RevocationOptionsDialog.cpp" line="43"/>
        <source>Revocation Reason (Text)</source>
        <translation>撤销原因（文本）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/RevocationOptionsDialog.cpp" line="44"/>
        <source>Revocation Options</source>
        <translation>撤销选项</translation>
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
        <translation>GpgFrontend 支持多种 OpenPGP 后端。除 GnuPG 外，还可使用基于 Rust 的引擎（rPGP），让您自由选择最合适的后端。以下详情介绍本版本编译的 rPGP 引擎。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="716"/>
        <source>Engine Version:</source>
        <translation>引擎版本：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="718"/>
        <source>Rust Compiler:</source>
        <translation>Rust 编译器：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="721"/>
        <source>Target:</source>
        <translation>目标平台：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="725"/>
        <source>Build Profile:</source>
        <translation>构建配置文件：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="730"/>
        <source>rPGP Engine</source>
        <translation>rPGP 引擎</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="737"/>
        <source>Key Dependencies</source>
        <translation>关键依赖项</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="754"/>
        <source>Copy Engine Information</source>
        <translation>复制引擎信息</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::RpgpTab</name>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsRpgp.cpp" line="43"/>
        <source>Password Cache</source>
        <translation>口令缓存</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsRpgp.cpp" line="46"/>
        <source>Password Cache TTL (minutes):</source>
        <translation>口令缓存 TTL（分钟）：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsRpgp.cpp" line="48"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsRpgp.cpp" line="55"/>
        <source> min</source>
        <translation> 分钟</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsRpgp.cpp" line="50"/>
        <source>Idle time the rPGP engine keeps an entered passphrase cached. The window is renewed each time the passphrase is used.</source>
        <translation>rPGP 引擎保持已输入口令缓存的空闲时间。每次使用口令时，该计时窗口会重置。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsRpgp.cpp" line="53"/>
        <source>Password Cache Max TTL (minutes):</source>
        <translation>口令缓存最大 TTL（分钟）：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsRpgp.cpp" line="57"/>
        <source>Absolute lifetime of a cached passphrase, measured from when it was first entered, regardless of use. Never shorter than the TTL.</source>
        <translation>缓存口令的绝对生存时间，从首次输入时开始计算，无论是否使用。不得短于 TTL。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsRpgp.cpp" line="61"/>
        <source>These options only apply to the rPGP engine&apos;s in-memory passphrase cache.</source>
        <translation>这些选项仅适用于 rPGP 引擎的内存口令缓存。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsRpgp.cpp" line="64"/>
        <source>Passphrase Prompt</source>
        <translation>口令提示</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsRpgp.cpp" line="68"/>
        <source>Passphrase Prompt Timeout (seconds):</source>
        <translation>口令提示超时（秒）：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsRpgp.cpp" line="70"/>
        <source> s</source>
        <translation> 秒</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsRpgp.cpp" line="71"/>
        <source>Never</source>
        <translation>从不</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsRpgp.cpp" line="73"/>
        <source>Time the passphrase prompt waits for an answer before it closes itself and cancels the operation. Set to 0 to let it wait indefinitely.</source>
        <translation>口令提示等待回答的时间，超时后自动关闭并取消操作。设为 0 表示无限等待。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsRpgp.cpp" line="78"/>
        <source>Applies to the passphrase prompt GpgFrontend shows for the rPGP engine. GnuPG keys are unlocked through pinentry, which has its own timeout.</source>
        <translation>适用于 rPGP 引擎时 GpgFrontend 显示的口令提示。GnuPG 密钥通过 pinentry 解锁，其拥有独立的超时设置。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsRpgp.cpp" line="82"/>
        <source>Passphrase Encryption</source>
        <translation>口令加密</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsRpgp.cpp" line="87"/>
        <source>Argon2 Parameters:</source>
        <translation>Argon2 参数：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsRpgp.cpp" line="88"/>
        <source>High memory, 2 GiB</source>
        <translation>高内存，2 GiB</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsRpgp.cpp" line="90"/>
        <source>Low memory, 64 MiB</source>
        <translation>低内存，64 MiB</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsRpgp.cpp" line="93"/>
        <source>How much work it takes to turn the passphrase into an encryption key. More memory makes a stolen message far more expensive to crack.</source>
        <translation>将口令转换为加密密钥所需的工作量。内存越多，破解被盗消息的代价就越高。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsRpgp.cpp" line="98"/>
        <source>Decrypting a message needs as much memory as encrypting it, on every machine that opens it. Choose the low-memory option if this computer or the recipient&apos;s cannot spare 2 GiB. This applies only to messages encrypted from now on. </source>
        <translation>解密消息所需的内存与加密时相同，且每台打开消息的机器都需要。如果本机或接收者的机器无法提供 2 GiB 内存，请选择低内存选项。此设置仅影响从现在起加密的消息。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::SecretEntryPanel</name>
    <message>
        <location filename="../../../../src/ui/widgets/SecretEntryPanel.cpp" line="65"/>
        <source>Generate</source>
        <translation>生成</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/SecretEntryPanel.cpp" line="68"/>
        <source>Invent a strong passphrase and show it, so you can write it down</source>
        <translation>创建一个强口令并显示它，以便您记下来。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/SecretEntryPanel.cpp" line="231"/>
        <source>Generate a strong passphrase</source>
        <translation>生成一个强口令</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/SecretEntryPanel.cpp" line="400"/>
        <source>A passphrase could not be generated.</source>
        <translation>无法生成口令。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/SecretEntryPanel.cpp" line="419"/>
        <source>Copied to the clipboard. Keep it somewhere safe: it cannot be recovered.</source>
        <translation>已复制到剪贴板。请妥善保管：它无法恢复。</translation>
    </message>
    <message>
        <source>Copied to the clipboard. Save it somewhere safe now — it is not stored anywhere, and it cannot be recovered later.</source>
        <translation type="vanished">已复制到剪贴板。请立即将其保存在安全的地方——它不会存储在任何地方，且以后无法恢复。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::SetOwnerTrustLevel</name>
    <message>
        <location filename="../../../../src/ui/function/SetOwnerTrustLevel.cpp" line="47"/>
        <source>Undefined</source>
        <translation>未定义</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/SetOwnerTrustLevel.cpp" line="47"/>
        <source>Never</source>
        <translation>绝不信任</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/SetOwnerTrustLevel.cpp" line="47"/>
        <source>Marginal</source>
        <translation>有限信任</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/SetOwnerTrustLevel.cpp" line="47"/>
        <source>Full</source>
        <translation>完全信任</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/SetOwnerTrustLevel.cpp" line="48"/>
        <source>Ultimate</source>
        <translation>绝对信任</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/SetOwnerTrustLevel.cpp" line="73"/>
        <source>Modify Owner Trust Level</source>
        <translation>修改所有者信任级别</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/SetOwnerTrustLevel.cpp" line="74"/>
        <source>Trust for the Key Pair:</source>
        <translation>对密钥对的信任：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/SetOwnerTrustLevel.cpp" line="84"/>
        <source>Failed</source>
        <translation>失败</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/SetOwnerTrustLevel.cpp" line="85"/>
        <source>Modify Owner Trust Level failed.</source>
        <translation>修改所有者信任级别失败。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::SettingsDialog</name>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="96"/>
        <source>General</source>
        <translation>通用</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="97"/>
        <source>Appearance</source>
        <translation>外观</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="126"/>
        <source>Network</source>
        <translation>网络</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="98"/>
        <source>Key Databases</source>
        <translation>密钥数据库</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="89"/>
        <source>Application</source>
        <translation>应用程序</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="90"/>
        <source>Keys &amp; Engines</source>
        <translation>密钥与引擎</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="91"/>
        <source>Features</source>
        <translation>功能</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="92"/>
        <source>System</source>
        <translation>系统</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="99"/>
        <source>GnuPG</source>
        <translation>GnuPG</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="100"/>
        <source>Advanced</source>
        <translation>高级</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="112"/>
        <source>startup</source>
        <translation>启动</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="112"/>
        <source>confirm import</source>
        <translation>确认导入</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="112"/>
        <source>language</source>
        <translation>语言</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="112"/>
        <source>locale</source>
        <translation>区域</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="113"/>
        <source>translation</source>
        <translation>翻译</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="113"/>
        <source>data</source>
        <translation>数据</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="113"/>
        <source>cache</source>
        <translation>缓存</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="117"/>
        <source>theme</source>
        <translation>主题</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="117"/>
        <source>icon</source>
        <translation>图标</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="117"/>
        <source>font size</source>
        <translation>字体大小</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="117"/>
        <source>font family</source>
        <translation>字体族</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="118"/>
        <source>toolbar</source>
        <translation>工具栏</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="118"/>
        <source>actions</source>
        <translation>动作</translation>
    </message>
    <message>
        <source>instant messaging</source>
        <translation type="vanished">即时通讯</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="118"/>
        <source>text editor</source>
        <translation>文本编辑器</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="118"/>
        <source>status panel</source>
        <translation>状态面板</translation>
    </message>
    <message>
        <source>text direction</source>
        <translation type="vanished">文本方向</translation>
    </message>
    <message>
        <source>right-to-left</source>
        <translation type="vanished">从右到左</translation>
    </message>
    <message>
        <source>rtl</source>
        <translation type="vanished">从右到左</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="119"/>
        <source>arabic</source>
        <translation>阿拉伯语</translation>
    </message>
    <message>
        <source>hebrew</source>
        <translation type="vanished">希伯来语</translation>
    </message>
    <message>
        <source>persian</source>
        <translation type="vanished">波斯语</translation>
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
        <translation>超时</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="129"/>
        <source>connection</source>
        <translation>连接</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="135"/>
        <source>keyring</source>
        <translation>密钥环</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="135"/>
        <source>gpg home</source>
        <translation>GnuPG 主目录</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="135"/>
        <source>database path</source>
        <translation>数据库路径</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="136"/>
        <source>built-in</source>
        <translation>内置</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="136"/>
        <source>default</source>
        <translation>默认</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="139"/>
        <source>Key Generation</source>
        <translation>密钥生成</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="141"/>
        <source>profile</source>
        <translation>配置文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="141"/>
        <source>algorithm</source>
        <translation>算法</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="141"/>
        <source>user id</source>
        <translation>用户 ID</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="142"/>
        <source>quick generate</source>
        <translation>快速生成</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="142"/>
        <source>pattern</source>
        <translation>模式</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="142"/>
        <source>new key</source>
        <translation>新密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="149"/>
        <source>gpgme</source>
        <translation>GPGME</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="149"/>
        <source>gpgconf</source>
        <translation>gpgconf</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="149"/>
        <source>binary path</source>
        <translation>二进制路径</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="149"/>
        <source>custom install</source>
        <translation>自定义安装</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="150"/>
        <source>password cache</source>
        <translation>密码缓存</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="150"/>
        <source>reload</source>
        <translation>重新加载</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="150"/>
        <source>restart</source>
        <translation>重启</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="150"/>
        <source>gpg-agent</source>
        <translation>gpg-agent</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="151"/>
        <source>maintenance</source>
        <translation>维护</translation>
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
        <translation type="vanished">即时通讯</translation>
    </message>
    <message>
        <source>message book</source>
        <translation type="vanished">消息簿</translation>
    </message>
    <message>
        <source>phrase</source>
        <translation type="vanished">密码短语</translation>
    </message>
    <message>
        <source>fingerprint</source>
        <translation type="vanished">指纹</translation>
    </message>
    <message>
        <source>token</source>
        <translation type="vanished">令牌</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="162"/>
        <source>security level</source>
        <translation>安全级别</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="162"/>
        <source>PIN</source>
        <translation>PIN</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="162"/>
        <source>keychain</source>
        <translation>钥匙链</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="163"/>
        <source>log level</source>
        <translation>日志级别</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="163"/>
        <source>ring buffer</source>
        <translation>环形缓冲区</translation>
    </message>
    <message>
        <source>integrity check</source>
        <translation type="vanished">完整性检查</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="163"/>
        <source>ENV.ini</source>
        <translation>ENV.ini</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="186"/>
        <source>Search settings…</source>
        <translation>搜索设置…</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="239"/>
        <source>Settings</source>
        <translation>设置</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="445"/>
        <source>Restart Required</source>
        <translation>需要重启</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="446"/>
        <source>Some of your changes only take effect after GpgFrontend restarts.</source>
        <translation>部分更改仅在 GpgFrontend 重启后生效。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="448"/>
        <source>Some of your changes only take effect after the interface reloads.</source>
        <translation>部分更改仅在界面重新加载后生效。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="451"/>
        <source>Pages with changes that need this: %1.

Choose Cancel to discard everything you changed in this dialog and keep the current settings.</source>
        <translation>需要此操作的更改于 %1 进行。

选择“取消”可放弃此对话框中的所有更改并保留当前设置。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="456"/>
        <source>Save and Restart</source>
        <translation>保存并重启</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="456"/>
        <source>Save and Reload</source>
        <translation>保存并重新加载</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="493"/>
        <source>Operations Still Running</source>
        <translation>操作仍在运行</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="494"/>
        <source>Some key databases you changed or removed still have operations running:</source>
        <translation>您更改或移除的部分密钥数据库仍有操作正在运行：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="497"/>
        <source>They will finish against the key database as it was before. Apply the changes now?</source>
        <translation>这些操作将基于更改前的密钥数据库完成。现在应用更改吗？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="613"/>
        <source>System Default</source>
        <translation>系统默认</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsDialog.cpp" line="229"/>
        <source>Preferences</source>
        <translation>偏好</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::SigningKeysPicker</name>
    <message>
        <location filename="../../../../src/ui/dialog/KeysPicker.cpp" line="191"/>
        <source>Select Signing Key(s)</source>
        <translation>选择签名密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeysPicker.cpp" line="192"/>
        <source>Choose Signing Key(s) or Subkey(s)</source>
        <translation>选择签名密钥或子密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeysPicker.cpp" line="193"/>
        <source>Select the private key(s) or specific signing subkey(s) to use for this operation. Expand a key to choose a particular subkey.</source>
        <translation>选择用于此操作的私钥或特定签名子密钥。展开密钥以选择特定子密钥。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeysPicker.cpp" line="196"/>
        <source>Confirm</source>
        <translation>确认</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeysPicker.cpp" line="196"/>
        <source>Cancel</source>
        <translation>取消</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeysPicker.cpp" line="196"/>
        <source>No Key Selected</source>
        <translation>未选择密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/KeysPicker.cpp" line="197"/>
        <source>Please select at least one signing key or subkey.</source>
        <translation>请至少选择一个签名密钥或子密钥。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::SmartCardControllerDialog</name>
    <message>
        <source>Smart Card(s):</source>
        <translation type="vanished">智能卡: </translation>
    </message>
    <message>
        <source>Key Stub(s) in Key Database(s):</source>
        <translation type="vanished">在密钥数据库中的密钥存根:</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="166"/>
        <source>Change Name</source>
        <translation>修改名称</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="168"/>
        <source>Change Language</source>
        <translation>修改语言</translation>
    </message>
    <message>
        <source>Change Gender</source>
        <translation type="vanished">修改性别</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="172"/>
        <source>Change Login Data</source>
        <translation>修改登录信息</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="174"/>
        <source>Change Public Key URL</source>
        <translation>修改公钥链接</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="179"/>
        <source>Change PIN</source>
        <translation>修改PIN</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="181"/>
        <source>Change Admin PIN</source>
        <translation>修改管理员PIN</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="183"/>
        <source>Change Reset Code</source>
        <translation>修改重置代码</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="149"/>
        <source>Fetch</source>
        <translation>获取</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="126"/>
        <source>Slot</source>
        <translation>插槽</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="135"/>
        <source>Key Info (ki)</source>
        <translation>密钥信息 (ki)</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="136"/>
        <source>Additional Auth (aac)</source>
        <translation>附加认证 (aac)</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="137"/>
        <source>Biometric Terminal (bt)</source>
        <translation>生物识别终端 (bt)</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="138"/>
        <source>KDF Supported</source>
        <translation>支持KDF</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="188"/>
        <source>Restart All Gpg-Agents</source>
        <translation>重启所有Gpg-Agents</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="147"/>
        <source>Generate Card Keys</source>
        <translation>生成智能卡密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="150"/>
        <source>Refresh</source>
        <translation>刷新</translation>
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
        <translation>成功重启所有 GnuPG 组件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="210"/>
        <source>Failed Operation</source>
        <translation>操作失败</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="211"/>
        <source>Failed to restart all or one of the GnuPG&apos;s component(s)</source>
        <translation>无法重新启动所有或其中一个 GnuPG 组件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="241"/>
        <source>Generate card key failed.</source>
        <translation>生成智能卡密钥失败。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="105"/>
        <source>Smart Card Controller</source>
        <translation>智能卡控制器</translation>
    </message>
    <message>
        <source>OpenPGP Card Information</source>
        <translation type="vanished">OpenPGP智能卡信息</translation>
    </message>
    <message>
        <source>Basic Information</source>
        <translation type="vanished">基本信息</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="110"/>
        <source>Reader</source>
        <translation>读卡器</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="111"/>
        <source>Serial Number</source>
        <translation>序列号</translation>
    </message>
    <message>
        <source>Card Type</source>
        <translation type="vanished">卡片类型</translation>
    </message>
    <message>
        <source>Card Version</source>
        <translation type="vanished">卡片版本</translation>
    </message>
    <message>
        <source>App Type</source>
        <translation type="vanished">应用类型</translation>
    </message>
    <message>
        <source>App Version</source>
        <translation type="vanished">应用版本</translation>
    </message>
    <message>
        <source>Manufacturer ID</source>
        <translation type="vanished">制造商ID</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="112"/>
        <source>Manufacturer</source>
        <translation>制造商</translation>
    </message>
    <message>
        <source>Card Holder</source>
        <translation type="vanished">持卡人</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="115"/>
        <source>Language</source>
        <translation>语言</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="116"/>
        <source>Sex</source>
        <translation>性别</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="119"/>
        <source>Signature Counter</source>
        <translation>签名计数器</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="120"/>
        <source>CHV1 Cached</source>
        <translation>已缓存普通PIN</translation>
    </message>
    <message>
        <source>CHV Max Length</source>
        <translation type="vanished">PIN最大长度</translation>
    </message>
    <message>
        <source>CHV Retry Left</source>
        <translation type="vanished">PIN剩余重试次数</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="121"/>
        <source>KDF Status</source>
        <translation>密钥派生函数状态</translation>
    </message>
    <message>
        <source>UIF</source>
        <translation type="vanished">用户交互标志</translation>
    </message>
    <message>
        <source>Sign</source>
        <translation type="vanished">签名</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="362"/>
        <source>Enabled</source>
        <translation>已启用</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="363"/>
        <source>Disabled</source>
        <translation>已禁用</translation>
    </message>
    <message>
        <source>Encrypt</source>
        <translation type="vanished">加密</translation>
    </message>
    <message>
        <source>Authenticate</source>
        <translation type="vanished">认证</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="139"/>
        <source>Status Indicator</source>
        <translation>状态指示器</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="143"/>
        <source>No card detected</source>
        <translation>未检测到智能卡</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="145"/>
        <source>Cardholder</source>
        <translation>持卡人</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="146"/>
        <source>Access Codes</source>
        <translation>访问代码</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="148"/>
        <source>Move Key to Card</source>
        <translation>将密钥移至智能卡</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="151"/>
        <source>More Actions</source>
        <translation>更多操作</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="170"/>
        <source>Change Sex</source>
        <translation>修改性别</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="215"/>
        <source>Open GnuPG Smart Card HOWTO</source>
        <translation>打开GnuPG智能卡指南</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="310"/>
        <source>Unnamed Card</source>
        <translation>未命名卡</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="324"/>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="326"/>
        <source>%1, version %2</source>
        <translation>%1, 版本 %2</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="329"/>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="330"/>
        <source>Not set</source>
        <translation>未设置</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="333"/>
        <source>● Ready</source>
        <translation>● 就绪</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="345"/>
        <source>PIN</source>
        <translation>PIN</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="345"/>
        <source>Reset Code</source>
        <translation>重置码</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="346"/>
        <source>Admin PIN</source>
        <translation>管理员 PIN</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="352"/>
        <source>%1 n/a</source>
        <translation>%1 不可用</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="356"/>
        <source>%1 %2 left</source>
        <translation>剩余 %1 %2</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="359"/>
        <source>%1 retries left, maximum length %2</source>
        <translation>剩余 %1 次重试，最大长度 %2</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="365"/>
        <source>User Interaction Flag — Sign: %1 · Encrypt: %2 · Authenticate: %3</source>
        <translation>用户交互标志 — 签名: %1 · 加密: %2 · 认证: %3</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="410"/>
        <source>N/A</source>
        <translation>不适用</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="486"/>
        <source>Read the GnuPG Smart Card HOWTO</source>
        <translation>阅读 GnuPG 智能卡教程</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="576"/>
        <source>No Card</source>
        <translation>无卡片</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="577"/>
        <source>No smart card is currently selected.</source>
        <translation>当前未选择智能卡。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="584"/>
        <source>Not Supported</source>
        <translation>不支持</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="585"/>
        <source>Moving a key to a smart card is only supported for GnuPG key databases. The rpgp engine is not supported for this feature.</source>
        <translation>将密钥移至智能卡仅支持 GnuPG 密钥数据库。此功能不支持 rpgp 引擎。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="607"/>
        <source>Cardholder&apos;s Surname</source>
        <translation>持卡人姓氏</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="608"/>
        <source>Please enter your surname (e.g., Lee):</source>
        <translation>请输入您的姓氏 (如: 李):</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="613"/>
        <source>Cardholder&apos;s Given Name</source>
        <translation>持卡人名字</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="614"/>
        <source>Please enter your given name (e.g., Chris):</source>
        <translation>请输入您的名字 (如: 小明):</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="623"/>
        <source>Too Long</source>
        <translation>太长</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="624"/>
        <source>Combined name too long (max 39 characters).</source>
        <translation>姓名合并后太长 (最长39个字符)。</translation>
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
        <translation>选择要存储在 &apos;%1&apos; 中的性别</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="658"/>
        <source>Enter new value for attribute &apos;%1&apos;</source>
        <translation>请输入属性 &apos;%1&apos; 的新值</translation>
    </message>
    <message>
        <source>Status</source>
        <translation type="vanished">状态</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="376"/>
        <source>Not enabled</source>
        <translation>未启用</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="379"/>
        <source>Enabled (no protection)</source>
        <translation>启用 (无保护)</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="382"/>
        <source>Enabled with salt protection</source>
        <translation>已启用 (加盐保护)</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="317"/>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="385"/>
        <source>Unknown</source>
        <translation>未知</translation>
    </message>
    <message>
        <source>Key Information</source>
        <translation type="vanished">密钥信息</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="396"/>
        <source>No key information available.</source>
        <translation>未发现可用密钥信息</translation>
    </message>
    <message>
        <source>No.</source>
        <translation type="vanished">序号</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="127"/>
        <source>Fingerprint</source>
        <translation>指纹</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="126"/>
        <source>Created</source>
        <translation>创建时间</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="127"/>
        <source>Grip</source>
        <translation>内部密钥标识符</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="126"/>
        <source>Type</source>
        <translation>类型</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="107"/>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="113"/>
        <source>Card</source>
        <translation>智能卡</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="109"/>
        <source>Identity</source>
        <translation>身份</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="114"/>
        <source>Application</source>
        <translation>应用</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="118"/>
        <source>Access &amp; Status</source>
        <translation>访问与状态</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="123"/>
        <source>Keys on Card</source>
        <translation>智能卡上的密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="126"/>
        <source>Algorithm</source>
        <translation>算法</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="126"/>
        <source>Usage</source>
        <translation>用法</translation>
    </message>
    <message>
        <source>Curve</source>
        <translation type="vanished">密钥曲线</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="134"/>
        <source>Extended Capabilities</source>
        <translation>扩展能力</translation>
    </message>
    <message>
        <source>Key Info (ki): %1</source>
        <translation type="vanished">密钥信息 (ki): %1</translation>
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
        <translation type="vanished">额外认证 (aac): %1</translation>
    </message>
    <message>
        <source>Biometric Terminal (bt): %1</source>
        <translation type="vanished">生物终端 (bt): %1</translation>
    </message>
    <message>
        <source>KDF Supported: %1</source>
        <translation type="vanished">密钥派生函数支持: %1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="141"/>
        <source>Additional Info</source>
        <translation>额外信息</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="468"/>
        <source>No OpenPGP Smart Card Found</source>
        <translation>未发现OpenPGP智能卡</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="473"/>
        <source>No OpenPGP-compatible smart card has been detected.</source>
        <translation>未检测到兼容 OpenPGP 的智能卡。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="474"/>
        <source>An OpenPGP Smart Card is a physical device that securely stores your private cryptographic keys and can be used for digital signing, encryption, and authentication. Popular examples include YubiKey, Nitrokey, and other GnuPG-compatible tokens.</source>
        <translation>OpenPGP 智能卡是一种物理设备，可以安全地存储你的私有加密密钥，并可用于数字签名、加密和认证。流行的例子包括 YubiKey、Nitrokey 和其他 GnuPG 兼容令牌。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="480"/>
        <source>Make sure your card is inserted and properly recognized by the system. You can also try reconnecting the card or restarting the application.</source>
        <translation>确保您的卡已插入并被系统正确识别。您也可以尝试重新连接卡或重启应用程序。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="495"/>
        <source>Note: Smart card support of GpgFrontend requires GnuPG version 2.3.0 or later.</source>
        <translation>注意：GpgFrontend 的智能卡支持需要 GnuPG 2.3.0 或更高版本。</translation>
    </message>
    <message>
        <source>Read the GnuPG Smart Card HOWTO: </source>
        <translation type="vanished">阅读 GnuPG 智能卡 HOWTO：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="642"/>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="657"/>
        <source>Modify Card Attribute</source>
        <translation>修改智能卡属性</translation>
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
        <translation>属性操作成功完成。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="240"/>
        <source>Error</source>
        <translation>错误</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="691"/>
        <source>PIN operation completed successfully.</source>
        <translation>PIN操作成功完成。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="668"/>
        <source>Not known</source>
        <translation>未知</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="668"/>
        <source>Not applicable</source>
        <translation>不适用</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/SmartCardControllerDialog.cpp" line="195"/>
        <source>Restarting</source>
        <translation>正在重启</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::StatusDockPresenter</name>
    <message>
        <location filename="../../../../src/ui/widgets/StatusDockPresenter.cpp" line="522"/>
        <source>Expand</source>
        <translation>展开</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/StatusDockPresenter.cpp" line="522"/>
        <source>Collapse</source>
        <translation>收起</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/StatusDockPresenter.cpp" line="523"/>
        <location filename="../../../../src/ui/widgets/StatusDockPresenter.cpp" line="539"/>
        <source>Expand Status Panel</source>
        <translation>展开状态面板</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/StatusDockPresenter.cpp" line="524"/>
        <source>Collapse Status Panel</source>
        <translation>收起状态面板</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/StatusDockPresenter.cpp" line="574"/>
        <source>Close Status Panel</source>
        <translation>关闭状态面板</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::StatusIndicatorInfo</name>
    <message>
        <location filename="../../../../src/ui/widgets/StatusIndicatorInfo.cpp" line="57"/>
        <source>Click to manage profiles.</source>
        <translation>点击管理配置文件。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/StatusIndicatorInfo.cpp" line="62"/>
        <source>Click to see the full status.</source>
        <translation>点击查看完整状态。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/StatusIndicatorInfo.cpp" line="74"/>
        <source>Profile</source>
        <translation>配置文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/StatusIndicatorInfo.cpp" line="82"/>
        <source>%1 (temporary)</source>
        <translation>%1（临时）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/StatusIndicatorInfo.cpp" line="89"/>
        <source>Opened from a file, and not kept on this computer. Closing asks whether to save the changes back into it.</source>
        <translation>从文件打开，不保留在此计算机上。关闭时会询问是否将更改保存回该文件。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/StatusIndicatorInfo.cpp" line="94"/>
        <source>Not kept on this computer. Everything in it is destroyed when this window closes.</source>
        <translation>不保留在此计算机上。此窗口关闭时，其中的所有内容都会被销毁。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/StatusIndicatorInfo.cpp" line="99"/>
        <source>This window&apos;s profile — its own settings, keys and saved state</source>
        <translation>此窗口的配置文件——其自己的设置、密钥和已保存状态</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/StatusIndicatorInfo.cpp" line="110"/>
        <source>Kept in %1.</source>
        <translation>保存在%1中。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/StatusIndicatorInfo.cpp" line="118"/>
        <source>This profile&apos;s own key is held in memory only.</source>
        <translation>此配置文件的密钥仅保存在内存中。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/StatusIndicatorInfo.cpp" line="142"/>
        <source>Current OpenPGP backend and version</source>
        <translation>当前 OpenPGP 后端及版本</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/StatusIndicatorInfo.cpp" line="146"/>
        <source>Key database: %1</source>
        <translation>密钥数据库：%1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/StatusIndicatorInfo.cpp" line="163"/>
        <source>Portable Mode</source>
        <translation>便携模式</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/StatusIndicatorInfo.cpp" line="165"/>
        <source>Installed Mode</source>
        <translation>已安装模式</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/StatusIndicatorInfo.cpp" line="170"/>
        <source>Running from the folder it was unpacked into, taking its settings and keys along with it.</source>
        <translation>从其解压到的文件夹运行，设置和密钥随其移动。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/StatusIndicatorInfo.cpp" line="174"/>
        <source>Installed on this computer, with its settings and keys kept in this user&apos;s data folder.</source>
        <translation>已安装在此计算机上，设置和密钥保留在此用户的数据文件夹中。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/StatusIndicatorInfo.cpp" line="178"/>
        <source>This profile keeps its own keys, separate from the rest of the computer.</source>
        <translation>此配置文件拥有自己的密钥，独立于计算机其他部分。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::StatusTab</name>
    <message>
        <source>Application Status</source>
        <translation type="vanished">应用程序状态</translation>
    </message>
    <message>
        <source>Default</source>
        <translation type="vanished">默认</translation>
    </message>
    <message>
        <source>Standard</source>
        <translation type="vanished">标准</translation>
    </message>
    <message>
        <source>Enhanced</source>
        <translation type="vanished">增强</translation>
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
        <translation>便携模式</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="488"/>
        <source>Installed Mode</source>
        <translation>安装模式</translation>
    </message>
    <message>
        <source>Self-Check Active</source>
        <translation type="vanished">自检已启用</translation>
    </message>
    <message>
        <source>Self-Check Disabled</source>
        <translation type="vanished">自检已禁用</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="614"/>
        <source>Active</source>
        <translation>已启用</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="614"/>
        <source>Disabled</source>
        <translation>已禁用</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="623"/>
        <source>Default Pinentry Program</source>
        <translation>默认 Pinentry 程序</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="464"/>
        <source>Secure Level:</source>
        <translation>安全级别：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="461"/>
        <source>Application Key Protection:</source>
        <translation>应用密钥保护：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="468"/>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="490"/>
        <source>System Credential Store:</source>
        <translation>系统凭据存储：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="469"/>
        <source>Unavailable</source>
        <translation>不可用</translation>
    </message>
    <message>
        <source>Credential Store Detail:</source>
        <translation type="vanished">凭据存储详情：</translation>
    </message>
    <message>
        <source>Security Level:</source>
        <translation type="vanished">安全级别：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="487"/>
        <source>Running Mode:</source>
        <translation>运行模式：</translation>
    </message>
    <message>
        <source>Self-Check Status:</source>
        <translation type="vanished">自检状态：</translation>
    </message>
    <message>
        <source>GnuPG Home Path Detail:</source>
        <translation type="vanished">GnuPG 主目录路径详情：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="613"/>
        <source>GnuPG Offline Mode:</source>
        <translation>GnuPG 离线模式：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="621"/>
        <source>Pinentry Program Path:</source>
        <translation>Pinentry 程序路径：</translation>
    </message>
    <message>
        <source>Profile:</source>
        <translation type="vanished">配置文件：</translation>
    </message>
    <message>
        <source>Profile Type:</source>
        <translation type="vanished">配置文件类型：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="580"/>
        <source>Profile Folder:</source>
        <translation>配置文件目录：</translation>
    </message>
    <message>
        <source>Keys:</source>
        <translation type="vanished">密钥：</translation>
    </message>
    <message>
        <source>Inside this profile</source>
        <translation type="vanished">此配置文件中</translation>
    </message>
    <message>
        <source>System keyring</source>
        <translation type="vanished">系统密钥环</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="587"/>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="589"/>
        <source>Workspace:</source>
        <translation>工作区：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="587"/>
        <source>None</source>
        <translation>无</translation>
    </message>
    <message>
        <source>Profile Layout Version:</source>
        <translation type="vanished">配置文件布局版本：</translation>
    </message>
    <message>
        <source>Imported From Package:</source>
        <translation type="vanished">从包导入：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="599"/>
        <source>Profiles Folder:</source>
        <translation>配置文件目录：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="574"/>
        <source>Profile</source>
        <translation>配置文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="479"/>
        <source>GnuPG Home:</source>
        <translation>GnuPG 主目录：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="480"/>
        <source>Unusable</source>
        <translation>不可用</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="494"/>
        <source>Application</source>
        <translation>应用程序</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="502"/>
        <source>Profile ID:</source>
        <translation>配置文件 ID：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="513"/>
        <source>Session Storage:</source>
        <translation>会话存储：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="524"/>
        <source>Profile Key:</source>
        <translation>配置文件密钥：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="525"/>
        <source>Held in memory only</source>
        <translation>仅在内存中持有</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="526"/>
        <source>The key that protects this profile&apos;s own saved data is never written here. Your OpenPGP keys are a separate thing and do live in the session storage above, because GnuPG needs real files for them.</source>
        <translation>保护此配置文件自身保存数据的密钥从不写入此处。您的 OpenPGP 密钥是独立存在的，它们确实存储在上面的会话存储中，因为 GnuPG 需要实际文件来管理它们。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="539"/>
        <source>Profile Key Rotation:</source>
        <translation>配置文件密钥轮换：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="540"/>
        <source>On a schedule</source>
        <translation>按计划</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="541"/>
        <source>New saved data uses the current period&apos;s key, and the keys that open what earlier periods wrote are kept alongside it.</source>
        <translation>新保存的数据使用当前周期的密钥，而用于打开早期周期所写数据的密钥会与当前密钥一同保留。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="551"/>
        <source>Profile Format Version:</source>
        <translation>配置文件格式版本：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="561"/>
        <source>Profile File:</source>
        <translation>配置文件：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="570"/>
        <source>Imported From:</source>
        <translation>导入自：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="603"/>
        <source>Folders</source>
        <translation>文件夹</translation>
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
        <translation>需要关注</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="650"/>
        <source>At a Glance</source>
        <translation>概览</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="667"/>
        <source>More details</source>
        <translation>更多详情</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="667"/>
        <source>Details</source>
        <translation>详情</translation>
    </message>
    <message>
        <source>Supported OpenPGP Engines</source>
        <translation type="vanished">支持的 OpenPGP 引擎</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="672"/>
        <source>Copy Status Information</source>
        <translation>复制状态信息</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="680"/>
        <source>These values reflect the current startup environment and may help when reporting issues.</source>
        <translation>这些值反映了当前的启动环境，在报告问题时可能会有所帮助。</translation>
    </message>
    <message>
        <source>Tip: These values reflect the current startup environment and may help when reporting issues.</source>
        <translation type="vanished">提示：这些值反映了当前的启动环境，可能在报告问题时有所帮助。</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::SubkeyGenerateDialog</name>
    <message>
        <source>Tipps: if the key pair has a passphrase, the subkey&apos;s passphrase must be equal to it.</source>
        <translation type="vanished">提示：如果密钥对设有口令，则子密钥的口令必须与之相同。</translation>
    </message>
    <message>
        <source>Generate New Subkey</source>
        <translation type="vanished">生成新子密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/SubkeyGenerateDialog.cpp" line="134"/>
        <source>Authentication</source>
        <translation>认证</translation>
    </message>
    <message>
        <source>Algorithm</source>
        <translation type="vanished">算法</translation>
    </message>
    <message>
        <source>Key Length</source>
        <translation type="vanished">密钥长度</translation>
    </message>
    <message>
        <source>Expire Date</source>
        <translation type="vanished">到期日期</translation>
    </message>
    <message>
        <source>Usage</source>
        <translation type="vanished">用法</translation>
    </message>
    <message>
        <source>Encrypt</source>
        <translation type="vanished">加密</translation>
    </message>
    <message>
        <source>Sign</source>
        <translation type="vanished">签名</translation>
    </message>
    <message>
        <source>Non Expired</source>
        <translation type="vanished">不过期</translation>
    </message>
    <message>
        <source>No Passphrase</source>
        <translation type="vanished">无密码</translation>
    </message>
    <message>
        <source>Second Algorithm</source>
        <translation type="vanished">次级算法</translation>
    </message>
    <message>
        <source>Second Key Length</source>
        <translation type="vanished">次级密钥长度</translation>
    </message>
    <message>
        <source>Note: post-quantum (PQC) subkey algorithms are unavailable here because the primary key uses the v4 key format. Generate a v6 key to use PQC algorithms.</source>
        <translation type="vanished">提示：此处不支持后量子（PQC）子密钥算法，因为主密钥使用的是 v4 密钥格式。请生成 v6 密钥以使用 PQC 算法。</translation>
    </message>
    <message>
        <source>Please give a valid subkey algorithm.</source>
        <translation type="vanished">请选择一个有效的子密钥算法。</translation>
    </message>
    <message>
        <source>Please give a valid second algorithm.</source>
        <translation type="vanished">请选择一个有效的次级算法。</translation>
    </message>
    <message>
        <source>Time to subkey expiration must not be less than 120 seconds.</source>
        <translation type="vanished">子密钥的到期时间不得少于120秒。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/SubkeyGenerateDialog.cpp" line="86"/>
        <source>Without a passphrase</source>
        <translation>无口令</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/SubkeyGenerateDialog.cpp" line="95"/>
        <location filename="../../../../src/ui/dialog/key_generate/SubkeyGenerateDialog.cpp" line="108"/>
        <location filename="../../../../src/ui/dialog/key_generate/SubkeyGenerateDialog.cpp" line="341"/>
        <source>Add Subkey</source>
        <translation>添加子密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/SubkeyGenerateDialog.cpp" line="109"/>
        <source>A new subkey for %1 (%2). Others who have your public key need its updated copy to use it.</source>
        <translation>为 %1（%2）创建的新子密钥。持有您公钥的其他人需要其更新后的副本才能使用它。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/SubkeyGenerateDialog.cpp" line="121"/>
        <source>What is the subkey for?</source>
        <translation>该子密钥用于什么？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/SubkeyGenerateDialog.cpp" line="129"/>
        <source>Encryption</source>
        <translation>加密</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/SubkeyGenerateDialog.cpp" line="130"/>
        <source>For messages and files others send to you.</source>
        <translation>用于他人发送给您的消息和文件。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/SubkeyGenerateDialog.cpp" line="131"/>
        <source>Signing</source>
        <translation>签名</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/SubkeyGenerateDialog.cpp" line="132"/>
        <source>For signing everyday, so the primary key can be kept somewhere safer.</source>
        <translation>用于日常签名，以便将主密钥保存在更安全的地方。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/SubkeyGenerateDialog.cpp" line="135"/>
        <source>For logging in, for example over SSH.</source>
        <translation>用于登录，例如通过 SSH。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/SubkeyGenerateDialog.cpp" line="145"/>
        <source>Not available for this key.</source>
        <translation>不适用于此密钥。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/SubkeyGenerateDialog.cpp" line="161"/>
        <location filename="../../../../src/ui/dialog/key_generate/SubkeyGenerateDialog.cpp" line="219"/>
        <source>Choose the algorithm, key length and usage yourself.</source>
        <translation>请自行选择算法、密钥长度和用法。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/SubkeyGenerateDialog.cpp" line="178"/>
        <source>Expires</source>
        <translation>到期时间</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/SubkeyGenerateDialog.cpp" line="189"/>
        <source>GnuPG asks for the key pair&apos;s passphrase. The subkey is protected by the same one.</source>
        <translation>GnuPG 会要求输入该密钥的口令。子密钥由同一口令保护。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/SubkeyGenerateDialog.cpp" line="201"/>
        <source>Post-quantum subkeys are not offered: this key uses the v4 key format. Generate a v6 key to use them.</source>
        <translation>不提供后量子子密钥：此密钥使用 v4 密钥格式。请生成 v6 密钥以使用它们。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/SubkeyGenerateDialog.cpp" line="210"/>
        <source>Generate</source>
        <translation>生成</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/SubkeyGenerateDialog.cpp" line="217"/>
        <source>Expert Mode</source>
        <translation>专家模式</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/SubkeyGenerateDialog.cpp" line="342"/>
        <source>The subkey would expire in less than two minutes. Choose a later date.</source>
        <translation>子密钥的到期时间不足两分钟。请选择更晚的日期。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/SubkeyGenerateDialog.cpp" line="353"/>
        <source>Generating</source>
        <translation>生成中</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/SubkeyGenerateDialog.cpp" line="364"/>
        <source>Error</source>
        <translation>错误</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/SubkeyGenerateDialog.cpp" line="365"/>
        <source>Unknown error occurred</source>
        <translation>发生未知错误</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/SubkeyGenerateDialog.cpp" line="391"/>
        <source>Subkey Added</source>
        <translation>子密钥已添加</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/SubkeyGenerateDialog.cpp" line="392"/>
        <source>The subkey was generated and added to the key pair.</source>
        <translation>子密钥已生成并添加到密钥对中。</translation>
    </message>
    <message>
        <source>Success</source>
        <translation type="vanished">成功</translation>
    </message>
    <message>
        <source>Subkey generation completed successfully.</source>
        <translation type="vanished">子密钥生成成功。</translation>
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
        <translation>无法读取文件 %1:
%2。</translation>
    </message>
    <message>
        <source>Open file</source>
        <translation type="vanished">打开文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/TextEdit.cpp" line="96"/>
        <location filename="../../../../src/ui/widgets/TextEdit.cpp" line="104"/>
        <source>Open File</source>
        <translation>打开文件</translation>
    </message>
    <message>
        <source>Error</source>
        <translation type="vanished">错误</translation>
    </message>
    <message>
        <source>Cannot open this file. Please make sure that this is a regular file and it&apos;s readable.</source>
        <translation type="vanished">无法打开此文件。请确保这是一个普通文件，并且有读取权限。</translation>
    </message>
    <message>
        <source>Cannot open this file. The file is TOO LARGE (&gt;1MB) for GpgFrontend Text Editor.</source>
        <translation type="vanished">无法打开此文件。文件对于 GpgFrontend 文本编辑器来说过大（&gt;1MB）。</translation>
    </message>
    <message>
        <source>File Open Error</source>
        <translation type="vanished">打开文件失败</translation>
    </message>
    <message>
        <source>The file &quot;%1&quot; could not be opened.</source>
        <translation type="vanished">无法打开文件 &quot;%1&quot;。</translation>
    </message>
    <message>
        <source>Binary File Detected</source>
        <translation type="vanished">检测到二进制文件</translation>
    </message>
    <message>
        <source>The file &quot;%1&quot; appears to be a binary file and will not be opened.</source>
        <translation type="vanished">文件&quot;%1&quot;似乎是二进制文件，无法打开。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/TextEdit.cpp" line="128"/>
        <source>Unknown Tab Type</source>
        <translation>未知标签类型</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/TextEdit.cpp" line="129"/>
        <source>The current tab has an unknown type. Cannot save.</source>
        <translation>当前标签类型未知，无法保存。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/TextEdit.cpp" line="148"/>
        <source>Unsupported Operation</source>
        <translation>不支持的操作</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/TextEdit.cpp" line="149"/>
        <source>Saving is not supported for tabs of type &apos;%1&apos;.</source>
        <translation>不支持对标签类型 &apos;%1&apos; 的保存文件操作。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/TextEdit.cpp" line="254"/>
        <source>Save File</source>
        <translation>保存文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/TextEdit.cpp" line="339"/>
        <source>Unsaved Document</source>
        <translation>未保存的文档</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/TextEdit.cpp" line="340"/>
        <source>The document &quot;%1&quot; has been modified. Do you want to save your changes?</source>
        <translation>文档“%1”已被修改。是否要保存更改？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/TextEdit.cpp" line="343"/>
        <source>Note:</source>
        <translation>注意：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/TextEdit.cpp" line="344"/>
        <source>If you don&apos;t save, your changes will be lost.</source>
        <translation>如果您不保存这些文件，所有更改都将丢失。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/TextEdit.cpp" line="660"/>
        <source>No document to print.</source>
        <translation>没有要打印的文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/TextEdit.cpp" line="218"/>
        <source>Cannot save &quot;%1&quot;.
%2</source>
        <translation>无法保存“%1”。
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
        <translation>打开文件失败</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/TextEditTabWidget.cpp" line="298"/>
        <source>The file &quot;%1&quot; could not be opened.</source>
        <translation>无法打开文件 &quot;%1&quot;。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/TextEditTabWidget.cpp" line="171"/>
        <source>Close</source>
        <translation>关闭</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/TextEditTabWidget.cpp" line="172"/>
        <source>Copy Path</source>
        <translation>复制路径</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/TextEditTabWidget.cpp" line="173"/>
        <source>Reveal in File Browser</source>
        <translation>在文件浏览器中显示</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/TextEditTabWidget.cpp" line="278"/>
        <source>The file does not exist.</source>
        <translation>文件不存在。</translation>
    </message>
    <message>
        <source>The file &quot;%1&quot; is larger than 1 MB and will not be opened in the text editor.</source>
        <translation type="vanished">文件&quot;%1&quot;大于1 MB，无法在文本编辑器中打开。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/TextEditTabWidget.cpp" line="287"/>
        <source>The file &quot;%1&quot; is larger than 4 MB and will not be opened in the text editor.</source>
        <translation>文件&quot;%1&quot;大于4 MB，无法在文本编辑器中打开。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/TextEditTabWidget.cpp" line="306"/>
        <source>The file &quot;%1&quot; appears to be a binary file and will not be opened.</source>
        <translation>文件&quot;%1&quot;似乎是二进制文件，无法打开。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/TextEditTabWidget.cpp" line="353"/>
        <source>The file &quot;%1&quot; does not exist.</source>
        <translation>文件&quot;%1&quot;不存在。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/TextEditTabWidget.cpp" line="575"/>
        <source>Select Default Path</source>
        <translation>选择默认路径</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/TextEditTabWidget.cpp" line="645"/>
        <location filename="../../../../src/ui/widgets/TextEditTabWidget.cpp" line="1201"/>
        <source>Workspace</source>
        <translation>工作空间</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/TextEditTabWidget.cpp" line="1173"/>
        <source>Directory Permission Denied</source>
        <translation>目录权限不足</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/TextEditTabWidget.cpp" line="1174"/>
        <source>You do not have permission to access the directory &quot;%1&quot;.</source>
        <translation>您没有权限访问目录 &quot;%1&quot;。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/TextEditTabWidget.cpp" line="1196"/>
        <source>Root</source>
        <translation>根目录</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/TextEditTabWidget.cpp" line="175"/>
        <source>Show Open Tabs</source>
        <translation>显示打开的标签页</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/TextEditTabWidget.cpp" line="1333"/>
        <source>Not saved to a file</source>
        <translation>未保存到文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/TextEditTabWidget.cpp" line="1335"/>
        <source>Unsaved changes</source>
        <translation>未保存的更改</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/TextEditTabWidget.cpp" line="1404"/>
        <source>Close Others</source>
        <translation>关闭其他</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/TextEditTabWidget.cpp" line="1405"/>
        <source>Close to the Right</source>
        <translation>关闭右侧</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/TextEditTabWidget.cpp" line="1406"/>
        <source>Close to the Left</source>
        <translation>关闭左侧</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/TextEditTabWidget.cpp" line="1407"/>
        <source>Close Unmodified</source>
        <translation>关闭未修改</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/TextEditTabWidget.cpp" line="1408"/>
        <source>Close All</source>
        <translation>关闭全部</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/TextEditTabWidget.cpp" line="1413"/>
        <source>Copy Name</source>
        <translation>复制名称</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::TranslatorsTab</name>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="387"/>
        <source>Thanks to all translators</source>
        <translation>感谢所有翻译者</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="397"/>
        <source>Translator information is not available.</source>
        <translation>翻译者信息不可用。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="401"/>
        <source>If you want to help improve localization, please read the &lt;a href=&apos;https://gpgfrontend.bktus.com/appendix/translate-interface/&apos;&gt;translation guide&lt;/a&gt;.!</source>
        <translation>如果您希望帮助改进本地化，请阅读&lt;a href=&apos;https://gpgfrontend.bktus.com/appendix/translate-interface/&apos;&gt;翻译指南&lt;/a&gt;。！</translation>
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
        <translation>正在取消...</translation>
    </message>
</context>
<context>
    <name>GpgFrontend::UI::Wizard</name>
    <message>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="222"/>
        <location filename="../../../../src/ui/dialog/Wizard.cpp" line="229"/>
        <source>Welcome to GpgFrontend</source>
        <translation>欢迎使用 GpgFrontend</translation>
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
        <translation>未定义</translation>
    </message>
    <message>
        <location filename="../../../../src/core/model/GpgKey.cpp" line="112"/>
        <source>Never</source>
        <translation>从不</translation>
    </message>
    <message>
        <location filename="../../../../src/core/model/GpgKey.cpp" line="114"/>
        <source>Marginal</source>
        <translation>边际</translation>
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
        <translation>终极</translation>
    </message>
</context>
<context>
    <name>ProfileAccessor</name>
    <message>
        <location filename="../../../../src/core/profile/ProfileAccessor.cpp" line="135"/>
        <source>an ordinary folder on this disk</source>
        <translation>此磁盘上的普通文件夹</translation>
    </message>
    <message>
        <location filename="../../../../src/core/profile/ProtectedFsProfileAccessor.cpp" line="236"/>
        <source>memory only; not written to your disk in the normal course of things</source>
        <translation>仅内存；正常情况下不会写入磁盘</translation>
    </message>
    <message>
        <location filename="../../../../src/core/profile/ProtectedFsProfileAccessor.cpp" line="242"/>
        <source>an encrypted folder this session alone can read</source>
        <translation>仅此会话可读取的加密文件夹</translation>
    </message>
    <message>
        <location filename="../../../../src/core/profile/ProtectedFsProfileAccessor.cpp" line="246"/>
        <source>an ordinary temporary folder on this disk</source>
        <translation>此磁盘上的普通临时文件夹</translation>
    </message>
</context>
<context>
    <name>ProfileSecureKeyManager</name>
    <message>
        <location filename="../../../../src/core/profile/ProfileSecureKeyManager.cpp" line="439"/>
        <source>this session&apos;s memory, and nowhere on this machine</source>
        <translation>此会话的内存中，不存储于本机任何位置</translation>
    </message>
</context>
<context>
    <name>QCoreApplication</name>
    <message>
        <location filename="../../../../src/core/utils/IOUtils.cpp" line="247"/>
        <source>File Hash Information</source>
        <translation>文件哈希信息</translation>
    </message>
    <message>
        <location filename="../../../../src/core/utils/IOUtils.cpp" line="221"/>
        <location filename="../../../../src/core/utils/IOUtils.cpp" line="264"/>
        <source>Filename</source>
        <translation>文件名</translation>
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
        <translation>文件大小</translation>
    </message>
    <message>
        <location filename="../../../../src/core/utils/IOUtils.cpp" line="262"/>
        <source>Error: cannot read target file</source>
        <translation>错误：无法读取目标文件</translation>
    </message>
    <message>
        <location filename="../../../../src/core/utils/IOUtils.cpp" line="296"/>
        <source>target path doesn&apos;t exists</source>
        <translation>目标路径不存在</translation>
    </message>
    <message>
        <location filename="../../../../src/core/utils/IOUtils.cpp" line="302"/>
        <source>do NOT have permission to write path</source>
        <translation>缺少写入路径的权限</translation>
    </message>
    <message>
        <location filename="../../../../src/core/utils/IOUtils.cpp" line="308"/>
        <source>do NOT have permission to read/write file</source>
        <translation>缺少读写文件的权限</translation>
    </message>
    <message>
        <location filename="../../../../src/core/utils/IOUtils.cpp" line="311"/>
        <source>Success</source>
        <translation>成功</translation>
    </message>
    <message>
        <source>Sync All Public Key</source>
        <translation type="vanished">同步所有公钥</translation>
    </message>
    <message>
        <source>You have not checked any public keys that you want to synchronize, do you want to synchronize all local public keys from the key server?</source>
        <translation type="vanished">您没有选中任何要同步的公钥，是否要从密钥服务器同步所有本地公钥？</translation>
    </message>
    <message>
        <source>Cannot Find GpgConf</source>
        <translation type="vanished">无法找到 GpgConf</translation>
    </message>
    <message>
        <source>Cannot Find GnuPG</source>
        <translation type="vanished">无法找到 GnuPG</translation>
    </message>
    <message>
        <source>Cannot get Infos from GpgConf</source>
        <translation type="vanished">无法从GpgConf获取信息</translation>
    </message>
    <message>
        <location filename="../../../../src/core/GFCoreInit.cpp" line="559"/>
        <source>Basic Path Initiation Failed</source>
        <translation>基本路径初始化失败</translation>
    </message>
    <message>
        <location filename="../../../../src/core/GFCoreInit.cpp" line="591"/>
        <location filename="../../../../src/core/GFCoreInit.cpp" line="680"/>
        <source>No Supported OpenPGP Engine Detected</source>
        <translation>未检测到受支持的 OpenPGP 引擎</translation>
    </message>
    <message>
        <location filename="../../../../src/core/GFCoreInit.cpp" line="636"/>
        <source>No valid Key Database</source>
        <translation>没有有效的密钥数据库</translation>
    </message>
    <message>
        <location filename="../../../../src/core/GFCoreInit.cpp" line="717"/>
        <source>GpgME Default Context Initiation Failed</source>
        <translation>GpgME 默认上下文初始化失败</translation>
    </message>
    <message>
        <location filename="../../../../src/core/GFCoreInit.cpp" line="739"/>
        <source>Gpg Default Key Database Initiation Failed</source>
        <translation>Gpg 默认密钥数据库初始化失败</translation>
    </message>
    <message>
        <location filename="../../../../src/core/GFCoreInit.cpp" line="1061"/>
        <source>The key database &quot;%1&quot; was still in use, so its folder was not renamed. It keeps its previous name.</source>
        <translation>密钥数据库 &quot;%1&quot; 仍在使用中，因此其文件夹未被重命名。它将保留之前的名称。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/GFCoreInit.cpp" line="1079"/>
        <source>The folder of the key database &quot;%1&quot; could not be renamed. It keeps its previous name.</source>
        <translation>密钥数据库 &quot;%1&quot; 的文件夹无法重命名。它将保留之前的名称。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/GFCoreInit.cpp" line="1235"/>
        <source>The default key database &quot;%1&quot; could not be opened.</source>
        <translation>无法打开默认密钥数据库 &quot;%1&quot;。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/GFCoreInit.cpp" line="1245"/>
        <source>No key database could be opened.</source>
        <translation>无法打开任何密钥数据库。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/GFCoreInit.cpp" line="1311"/>
        <source>This is a link to a folder elsewhere, not a key database folder.</source>
        <translation>这是指向其他位置文件夹的链接，不是密钥数据库文件夹。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/GFCoreInit.cpp" line="1315"/>
        <source>The folder is no longer there.</source>
        <translation>该文件夹已不存在。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/GFCoreInit.cpp" line="1325"/>
        <source>Only a folder directly inside the profile&apos;s key database folder can be deleted here.</source>
        <translation>只有直接位于配置文件的密钥数据库文件夹内的文件夹才能在此删除。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/GFCoreInit.cpp" line="1341"/>
        <source>The current configuration still refers to this folder.</source>
        <translation>当前配置仍引用此文件夹。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/GFCoreInit.cpp" line="1348"/>
        <source>The folder is still in use. Try again in a moment.</source>
        <translation>该文件夹仍在使用中。请稍后重试。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/GFCoreInit.cpp" line="1364"/>
        <source>Some files in the folder could not be deleted, so it is still there with part of its contents. What is left may no longer be usable as a key database.</source>
        <translation>文件夹中的部分文件无法删除，因此该文件夹仍然存在并保留了部分内容。剩余内容可能无法再作为密钥数据库使用。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/GpgFrontendUIInit.cpp" line="76"/>
        <source>Starting up...</source>
        <translation>正在启动...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/GpgFrontendUIInit.cpp" line="78"/>
        <source>Checking the GnuPG environment...</source>
        <translation>正在检查 GnuPG 环境...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/GpgFrontendUIInit.cpp" line="80"/>
        <source>Checking the rPGP engine...</source>
        <translation>正在检查 rPGP 引擎...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/GpgFrontendUIInit.cpp" line="82"/>
        <source>Resolving GnuPG paths...</source>
        <translation>正在解析 GnuPG 路径...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/GpgFrontendUIInit.cpp" line="84"/>
        <source>Preparing the OpenPGP backend engine...</source>
        <translation>正在准备 OpenPGP 后端引擎...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/GpgFrontendUIInit.cpp" line="86"/>
        <source>Building the default engine context...</source>
        <translation>正在构建默认引擎上下文...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/GpgFrontendUIInit.cpp" line="89"/>
        <source>Loading key databases...</source>
        <translation>正在加载密钥数据库...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/GpgFrontendUIInit.cpp" line="93"/>
        <source>Loading key database &quot;%1&quot;...</source>
        <translation>正在加载密钥数据库 &quot;%1&quot;...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/GpgFrontendUIInit.cpp" line="96"/>
        <source>Scanning modules...</source>
        <translation>正在扫描模块...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/GpgFrontendUIInit.cpp" line="98"/>
        <source>Verifying modules...</source>
        <translation>正在验证模块...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/GpgFrontendUIInit.cpp" line="101"/>
        <source>Loading modules...</source>
        <translation>正在加载模块...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/GpgFrontendUIInit.cpp" line="102"/>
        <source>Loading module &quot;%1&quot;...</source>
        <translation>正在加载模块 &quot;%1&quot;...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/GpgFrontendUIInit.cpp" line="105"/>
        <source>Ready.</source>
        <translation>就绪。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/GpgFrontendUIInit.cpp" line="179"/>
        <source>Starting GpgFrontend</source>
        <translation>启动 GpgFrontend</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/GpgFrontendUIInit.cpp" line="140"/>
        <source>Preparing OpenPGP Environment</source>
        <translation>准备 OpenPGP 环境</translation>
    </message>
    <message>
        <source>Loading...</source>
        <translation type="vanished">加载中...</translation>
    </message>
    <message>
        <source>Loading essential information</source>
        <translation type="vanished">加载必要信息</translation>
    </message>
    <message>
        <source>GpgFrontend is checking your OpenPGP environment and preparing the default engine. This may take a few seconds.</source>
        <translation type="vanished">GpgFrontend 正在检查您的 OpenPGP 环境并准备默认引擎。这可能需要几秒钟。</translation>
    </message>
    <message>
        <source>Please keep this window open while the initialization is running.</source>
        <translation type="vanished">请在初始化运行时保持此窗口打开。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/GpgFrontendUIInit.cpp" line="237"/>
        <source>Cancel</source>
        <translation>取消</translation>
    </message>
    <message>
        <location filename="../../../../src/core/utils/GpgUtils.cpp" line="1278"/>
        <source>Built-in</source>
        <translation>内置</translation>
    </message>
    <message>
        <location filename="../../../../src/core/GFCoreInit.cpp" line="1363"/>
        <source>&quot;%1&quot; uses %2, which is not available. It was left as it is.</source>
        <translation>“%1”使用了 %2，但 %2 不可用。已保持原样。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/GFCoreInit.cpp" line="1445"/>
        <source>GpgFrontend is closing. Try again later.</source>
        <translation>GpgFrontend 正在关闭，请稍后重试。</translation>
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
        <translation>无法打开配置文件</translation>
    </message>
    <message>
        <source>Program Self-Test Failed</source>
        <translation type="vanished">程序自检失败</translation>
    </message>
    <message>
        <source>The application has detected an issue while verifying essential libraries and binaries that were digitally signed during the build. This means one or more files may have been altered or are being loaded from the wrong location. For security reasons, the program must now exit.</source>
        <translation type="vanished">应用程序在校验构建时已数字签名的核心库和二进制文件时检测到问题。这可能意味着有一个或多个文件被篡改，或从错误的位置加载。出于安全原因，程序将立即退出。</translation>
    </message>
    <message>
        <source>PIN Required</source>
        <translation type="vanished">需要输入 PIN</translation>
    </message>
    <message>
        <source>High security mode is enabled.</source>
        <translation type="vanished">已启用高安全模式。</translation>
    </message>
    <message>
        <source>To unlock the application please enter your PIN.</source>
        <translation type="vanished">请输入您的 PIN 以解锁应用程序。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="396"/>
        <source>Save Key Failed</source>
        <translation>保存密钥失败</translation>
    </message>
    <message>
        <source>Failed to save the secure key to disk at: %1</source>
        <translation type="vanished">无法将安全密钥保存到磁盘：%1</translation>
    </message>
    <message>
        <source>Please check your storage or try running as administrator.</source>
        <translation type="vanished">请检查您的存储空间或尝试以管理员身份运行。</translation>
    </message>
    <message>
        <source>Time Rotation Secure Key Generation Failed</source>
        <translation type="vanished">时间轮换安全密钥生成失败</translation>
    </message>
    <message>
        <source>Failed to generate a salt; falling back to less-secure key.</source>
        <translation type="vanished">无法生成盐值，将回退使用较低安全性的密钥。</translation>
    </message>
    <message>
        <source>Failed to derive time-rotated key; falling back to less-secure key.</source>
        <translation type="vanished">无法派生时间轮换密钥，将回退使用较低安全性的密钥。</translation>
    </message>
    <message>
        <source>Encrypt Key Failed</source>
        <translation type="vanished">加密密钥失败</translation>
    </message>
    <message>
        <source>Failed to encrypt the secure key with your PIN. The key will not be saved to disk.</source>
        <translation type="vanished">无法使用您的 PIN 加密安全密钥。该密钥不会被保存到磁盘。</translation>
    </message>
    <message>
        <source>Failed to generate a secure application key using OpenSSL. A less secure fallback key will be used. Please check your system&apos;s cryptography support.</source>
        <translation type="vanished">使用 OpenSSL 生成安全应用密钥失败，将回退使用较低安全性的密钥。请检查系统的加密支持。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="431"/>
        <source>Secure Key Generation Failed</source>
        <translation>安全密钥生成失败</translation>
    </message>
    <message>
        <source>Failed to compute key ID.</source>
        <translation type="vanished">计算密钥 ID 失败。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="397"/>
        <source>The application secure key could not be saved: %1</source>
        <translation>无法保存应用安全密钥：%1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="400"/>
        <source>Anything saved now would be unreadable after a restart, so the application will not continue. Please check your storage and permissions.</source>
        <translation>现在保存的任何内容在重启后将无法读取，应用程序将不会继续运行。请检查您的存储和权限。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="410"/>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="419"/>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="439"/>
        <source>App Secure Key Error</source>
        <translation>应用安全密钥错误</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="411"/>
        <source>Failed to decrypt the application secure key. The key file may be corrupted.</source>
        <translation>无法解密应用安全密钥。密钥文件可能已损坏。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="413"/>
        <source>Please clear the secure key and try again.</source>
        <translation>请清除安全密钥后重试。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="420"/>
        <source>Failed to read the application secure key from disk at: %1</source>
        <translation>无法从磁盘读取应用安全密钥：%1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="424"/>
        <source>Please ensure the key file exists and is accessible, or try re-initializing the secure key.</source>
        <translation>请确保密钥文件存在且可访问，或尝试重新初始化安全密钥。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="432"/>
        <source>Failed to generate an application secure key.</source>
        <translation>生成应用安全密钥失败。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="433"/>
        <source>Please check your system&apos;s cryptography support.</source>
        <translation>请检查系统的加密支持。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="232"/>
        <source>Reset Secure Key</source>
        <translation>重置安全密钥</translation>
    </message>
    <message>
        <source>The key file at %1 could not be removed.</source>
        <translation type="vanished">无法删除位于 %1 的密钥文件。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="459"/>
        <source>System Keychain Unavailable</source>
        <translation>系统钥匙链不可用</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="460"/>
        <source>The application key could not be protected using the system keychain, so it remains stored unprotected.</source>
        <translation>无法使用系统钥匙链保护应用密钥，因此该密钥仍以未受保护的方式存储。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="463"/>
        <source>This setting has been turned off. You can turn it on again once a keychain is available.</source>
        <translation>此设置已关闭。当钥匙链可用时，您可以重新开启。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="440"/>
        <source>The application secure key at %1 could not be read or rewritten.</source>
        <translation>无法读取或重写位于 %1 的应用安全密钥。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="244"/>
        <source>Secure Key Missing</source>
        <translation>安全密钥缺失</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="245"/>
        <source>The application key file is missing, but this profile still holds settings and data encrypted with it.</source>
        <translation>应用密钥文件缺失，但此配置文件仍保存着用它加密的设置和数据。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="249"/>
        <source>This usually means the data folder was restored or copied without the key file.</source>
        <translation>这通常意味着数据文件夹在恢复或复制时未包含密钥文件。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="252"/>
        <source>You can quit, put the key file back from your backup, and start the application again. Creating a new key instead lets the application start, but everything it previously encrypted becomes permanently unreadable.</source>
        <translation>您可以退出应用，从备份中恢复密钥文件，然后重新启动应用。若改为创建新密钥，应用可以启动，但之前用它加密的所有内容都将永久无法读取。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="256"/>
        <source>Expected key file: %1</source>
        <translation>预期密钥文件：%1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="259"/>
        <source>Create New Key</source>
        <translation>创建新密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="296"/>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="443"/>
        <source>Please check your storage and permissions.</source>
        <translation>请检查您的存储空间和权限。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="208"/>
        <source>Secure Key Unavailable</source>
        <translation>安全密钥不可用</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="164"/>
        <source>Process %1 on %2</source>
        <translation>进程 %1（位于 %2）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="168"/>
        <source>Another process</source>
        <translation>另一个进程</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="175"/>
        <source>Held by</source>
        <translation>持有者</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="181"/>
        <source>Only do this if you are certain no other GpgFrontend window has this profile open. If one does, both copies will corrupt the profile&apos;s stored data.</source>
        <translation>只有确定没有其他 GpgFrontend 窗口打开此配置文件时，才应执行此操作。若有，两个副本都会损坏此配置文件存储的数据。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="209"/>
        <source>The application key is protected by a secret kept in the system keychain, and that secret could not be read.</source>
        <translation>应用密钥受系统钥匙链中保存的机密保护，但无法读取该机密。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="213"/>
        <source>This usually means the keychain is locked, was reset, or this profile was copied from another computer or user account.</source>
        <translation>这通常意味着钥匙链已锁定、已被重置，或者此配置文件是从另一台计算机或用户账户复制的。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="217"/>
        <source>You can unlock the keychain and start the application again. Resetting the key instead lets the application start, but everything it previously encrypted becomes permanently unreadable.</source>
        <translation>您可以解锁钥匙链并重新启动应用程序。或者重置密钥以启动应用程序，但之前加密的所有内容将永久不可读。</translation>
    </message>
    <message>
        <source>Keychain backend: %1</source>
        <translation type="vanished">钥匙链后端：%1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="196"/>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="231"/>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="258"/>
        <source>Quit</source>
        <translation>退出</translation>
    </message>
    <message>
        <source>Everything the application has encrypted with the old key will be permanently unreadable.</source>
        <translation type="vanished">应用程序使用旧密钥加密的所有内容将永久不可读。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="87"/>
        <source>Reset the secure key?</source>
        <translation>重置安全密钥？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="60"/>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="76"/>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="84"/>
        <source>Reset to Default</source>
        <translation>重置为默认值</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="62"/>
        <source>Resetting removes the PIN and lets the application start, but everything it previously encrypted becomes permanently unreadable.</source>
        <translation>重置将移除 PIN 并允许应用程序启动，但之前加密的所有内容将永久不可读。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="65"/>
        <source>Resetting lets the application start, but everything it previously encrypted becomes permanently unreadable.</source>
        <translation>重置可以让应用程序启动，但之前加密的所有内容将永久不可读。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="70"/>
        <source>Only do this if you cannot recall the PIN. There is no other way to recover the key.</source>
        <translation>仅在您无法记起 PIN 时才执行此操作。没有其他方法可以恢复密钥。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="72"/>
        <source>You can unlock the keychain and start the application again instead. That costs nothing and leaves the key intact.</source>
        <translation>您可以解锁钥匙链并重新启动应用程序。这无需任何代价，且密钥保持完好。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="75"/>
        <source>Go Back</source>
        <translation>返回</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="85"/>
        <source>Everything the application has encrypted with the current key will be permanently unreadable.</source>
        <translation>应用程序使用当前密钥加密的所有内容将永久无法读取。</translation>
    </message>
    <message>
        <source>Open Profile</source>
        <translation type="vanished">打开配置文件</translation>
    </message>
    <message>
        <source>That passphrase did not open this file.</source>
        <translation type="vanished">该口令无法打开此文件。</translation>
    </message>
    <message>
        <source>Enter the passphrase that protects this file:</source>
        <translation type="vanished">输入保护此文件的口令：</translation>
    </message>
    <message>
        <source>It is open in process %1 on %2.</source>
        <translation type="vanished">它在进程 %1 中打开于 %2。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="166"/>
        <source>this computer</source>
        <translation>本计算机</translation>
    </message>
    <message>
        <source>Another process has it open.</source>
        <translation type="vanished">另一个进程已将其打开。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="171"/>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="285"/>
        <source>Profile Is Already Open</source>
        <translation>配置文件已打开</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="286"/>
        <source>This profile is already open in another window.</source>
        <translation>此配置文件已在另一个窗口中打开。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="172"/>
        <source>Opening it twice would corrupt its stored data.</source>
        <translation>重复打开会损坏其存储的数据。</translation>
    </message>
    <message>
        <source>Profile: %1</source>
        <translation type="vanished">配置文件：%1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="197"/>
        <source>Force Unlock</source>
        <translation>强制解锁</translation>
    </message>
    <message>
        <source>Only do this if you are certain no other GpgFrontend window has this profile open.</source>
        <translation type="vanished">仅当您确定没有其他 GpgFrontend 窗口打开此配置文件时才执行此操作。</translation>
    </message>
    <message>
        <source>If one does, both copies will corrupt the profile&apos;s stored data.</source>
        <translation type="vanished">如果有，两个副本都会损坏配置文件存储的数据。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="293"/>
        <source>Cannot Lock Profile</source>
        <translation>无法锁定配置文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="294"/>
        <source>The lock file at %1 could not be created.</source>
        <translation>无法创建位于 %1 的锁文件。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="311"/>
        <source>This profile is set to open only in storage that is not left readable on this disk, and none is available here.</source>
        <translation>此配置文件设置为只能在不保留在此磁盘上可读的存储中打开，并且此处无可用存储。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="316"/>
        <source>Change &apos;Profile package storage&apos; in Settings to allow an ordinary temporary folder.</source>
        <translation>在“设置”中更改“配置文件包存储”，以允许使用普通临时文件夹。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="320"/>
        <source>Cannot Open Profile Safely</source>
        <translation>无法安全打开配置文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="327"/>
        <source>Not Enough Room</source>
        <translation>空间不足</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="328"/>
        <source>There was not enough room to unpack this profile.</source>
        <translation>没有足够的空间来解压此配置文件。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="331"/>
        <source>Storage: %1</source>
        <translation>存储：%1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="333"/>
        <source>The file itself is fine — free some space and try again.</source>
        <translation>文件本身没有问题 — 释放一些空间后重试。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="340"/>
        <source>This Profile File Is Too Large</source>
        <translation>此配置文件文件过大</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="341"/>
        <source>Opening a profile file needs to hold all of it in memory at once, and this one is bigger than this version can manage.</source>
        <translation>打开配置文件文件需要一次性将其全部加载到内存中，而此文件的大小超出了本版本可管理的范围。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="347"/>
        <source>Size / limit: %1</source>
        <translation>大小/限制：%1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="349"/>
        <source>Nothing has been unpacked. This version cannot create a file this large either, so it was made somewhere else or has been damaged.</source>
        <translation>未解压任何内容。本版本也无法创建如此大的文件，因此该文件可能是在其他地方创建的，或者已损坏。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="356"/>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="128"/>
        <source>This File Has Been Altered</source>
        <translation>此文件已被修改</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="363"/>
        <source>a newer version</source>
        <translation>较新版本</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="367"/>
        <source>Profile Is Too New</source>
        <translation>配置文件太新</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="368"/>
        <source>Profile Cannot Be Opened</source>
        <translation>无法打开配置文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="369"/>
        <source>This application data was last used by %1, which stores it in a format this version does not understand.</source>
        <translation>此应用程序数据上次由 %1 使用，其存储格式此版本无法识别。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="373"/>
        <source>Continuing would damage it. Please use %1 or later, or start this version with a different profile.</source>
        <translation>继续操作会损坏数据。请使用 %1 或更高版本，或使用其他配置文件启动此版本。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="383"/>
        <source>Profile Upgrade Failed</source>
        <translation>配置文件升级失败</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="384"/>
        <source>Upgrading this profile stopped at step &apos;%1&apos;.</source>
        <translation>升级此配置文件在步骤 &apos;%1&apos; 处停止。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="387"/>
        <source>The profile is intact. Please report this.</source>
        <translation>配置文件完好无损。请报告此问题。</translation>
    </message>
    <message>
        <source>Continuing would damage it. Please use %1 or later, or start this version with a different data folder.</source>
        <translation type="vanished">继续操作会损坏数据。请使用 %1 或更高版本，或使用其他数据文件夹启动此版本。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="376"/>
        <source>Data folder: %1</source>
        <translation>数据文件夹：%1</translation>
    </message>
    <message>
        <source>The application secure key at %1 could not be read.</source>
        <translation type="vanished">无法读取位于 %1 的应用安全密钥。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="480"/>
        <source>Application Key Not Protected</source>
        <translation>应用密钥未受保护</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="481"/>
        <source>A PIN is configured, but the application key on disk is not encrypted.</source>
        <translation>已配置 PIN，但磁盘上的应用密钥未加密。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="484"/>
        <source>This can happen if a previous change was interrupted. The PIN setting has been turned off and the key is left as it is.</source>
        <translation>如果之前的更改被中断，则可能出现此情况。PIN 设置已关闭，密钥保持原样。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="130"/>
        <source>That PIN did not unlock the application key. Please try again.</source>
        <translation>该 PIN 无法解锁应用密钥。请重试。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="133"/>
        <source>If you have forgotten your PIN, the application key and everything encrypted with it cannot be recovered.</source>
        <translation>如果您忘记了PIN，应用密钥及其加密的所有内容将无法恢复。</translation>
    </message>
    <message>
        <source>Failed to decrypt the application secure key. Your PIN may be incorrect, or the key file may be corrupted.Please clear the secure key and try again.</source>
        <translation type="vanished">无法解密应用安全密钥。您的 PIN 可能不正确，或密钥文件已损坏。请清除安全密钥后重试。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="81"/>
        <source>Key Database Path Too Long</source>
        <translation>密钥数据库路径过长</translation>
    </message>
    <message>
        <source>This folder&apos;s path is too long for GnuPG&apos;s agent socket, so GnuPG could not start against it. Choose a folder with a shorter path.</source>
        <translation type="vanished">此文件夹的路径对于 GnuPG 的代理套接字来说过长，因此 GnuPG 无法针对该文件夹启动。请选择路径较短的文件夹。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="82"/>
        <source>This folder&apos;s path is too long for GnuPG&apos;s agent socket, and no short enough link to it could be made, so GnuPG could not start against it. Choose a folder with a shorter path.</source>
        <translation>此文件夹的路径对于 GnuPG 的代理套接字来说过长，且无法创建足够短的链接，因此 GnuPG 无法针对该文件夹启动。请选择路径较短的文件夹。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="100"/>
        <source>Active</source>
        <translation>活跃</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="101"/>
        <source>Inactive</source>
        <translation>未活跃</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="113"/>
        <source>GpgFrontend could not open this key database at the last start.</source>
        <translation>GpgFrontend 上次启动时无法打开此密钥数据库。</translation>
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
        <translation>不适用</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleMeta.cpp" line="53"/>
        <source>The signature shows this package was not altered after it was built. It does not show who built it: the key travels inside the package.</source>
        <translation>该签名表明此软件包在构建后未被篡改。它并不表明构建者是谁：密钥随软件包一同分发。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleMeta.cpp" line="69"/>
        <source>Verified by GpgFrontend</source>
        <translation>已由 GpgFrontend 验证</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleMeta.cpp" line="71"/>
        <source>Identifier</source>
        <translation>标识符</translation>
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
        <translation>来源</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleMeta.cpp" line="79"/>
        <source>Built into this application</source>
        <translation>内置于此应用程序</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleMeta.cpp" line="80"/>
        <source>Ships with GpgFrontend and is not loaded from disk.</source>
        <translation>随 GpgFrontend 附带，且不会从磁盘加载。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleMeta.cpp" line="84"/>
        <source>Signed package</source>
        <translation>已签名软件包</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleMeta.cpp" line="86"/>
        <source>Package</source>
        <translation>软件包</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleMeta.cpp" line="93"/>
        <source>Unsigned library</source>
        <translation>未签名库</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleMeta.cpp" line="94"/>
        <source>Loaded from a loose library, which nothing vouches for. Released builds ship signed packages only.</source>
        <translation>从无任何担保的独立库加载。发布版仅随附已签名软件包。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleMeta.cpp" line="111"/>
        <source>SDK ABI</source>
        <translation>SDK ABI</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleMeta.cpp" line="118"/>
        <source>Built for</source>
        <translation>构建目标</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleMeta.cpp" line="125"/>
        <source>Built against Qt</source>
        <translation>构建所用 Qt</translation>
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
        <translation>由软件包描述</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleMeta.cpp" line="164"/>
        <source>Claimed by the module</source>
        <translation>由模块声明</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleMeta.cpp" line="167"/>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="230"/>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageImportSummary.cpp" line="178"/>
        <location filename="../../../../src/ui/dialog/profile/ProfileCreateSummary.cpp" line="38"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="185"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="192"/>
        <source>Name</source>
        <translation>名称</translation>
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
        <translation>文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageImportSummary.cpp" line="53"/>
        <source>Unlock</source>
        <translation>解锁</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageImportSummary.cpp" line="117"/>
        <source>Choose the key package to import.</source>
        <translation>选择要导入的密钥包。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageImportSummary.cpp" line="119"/>
        <source>The key package cannot be read. Make sure it is a regular file you can open.</source>
        <translation>无法读取密钥包。请确保它是您可打开的正规文件。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageImportSummary.cpp" line="123"/>
        <source>This file is too large to be a key package.</source>
        <translation>此文件过大，无法作为密钥包。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageImportSummary.cpp" line="125"/>
        <source>Choose the key file that came with the package.</source>
        <translation>选择随密钥包提供的密钥文件。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageImportSummary.cpp" line="127"/>
        <source>The key file cannot be read. Make sure it is a regular file you can open.</source>
        <translation>无法读取密钥文件。请确保它是您可打开的正规文件。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageImportSummary.cpp" line="131"/>
        <source>This file is too large to be a key file.</source>
        <translation>此文件过大，无法作为密钥文件。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageImportSummary.cpp" line="133"/>
        <source>The key package and the key file are the same file. Choose the key file that came with the package.</source>
        <translation>密钥包和密钥文件是同一个文件。请选择随密钥包提供的密钥文件。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageImportSummary.cpp" line="137"/>
        <source>Enter the PIN that protects the key file.</source>
        <translation>输入保护密钥文件的 PIN。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageImportSummary.cpp" line="139"/>
        <source>Tick at least one key to import.</source>
        <translation>请至少勾选一个要导入的密钥。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageImportSummary.cpp" line="149"/>
        <source>The PIN is wrong, or this key file belongs to another package. Check both and try again.</source>
        <translation>PIN 错误，或此密钥文件属于另一个密钥包。请检查两者并重试。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageImportSummary.cpp" line="154"/>
        <source>The key file opened, but it does not belong to this package. Choose the key file exported with it.</source>
        <translation>密钥文件已打开，但它不属于此密钥包。请选择与该密钥包一同导出的密钥文件。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageImportSummary.cpp" line="159"/>
        <source>The key package could not be read.</source>
        <translation>无法读取密钥包。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageImportSummary.cpp" line="162"/>
        <source>The key file could not be read.</source>
        <translation>无法读取密钥文件。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageImportSummary.cpp" line="165"/>
        <source>None of the ticked keys could be read from the package.</source>
        <translation>无法从密钥包中读取任何已勾选的密钥。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageImportSummary.cpp" line="170"/>
        <source>The package opened, but its keys could not be imported into this key database.</source>
        <translation>密钥包已打开，但其中的密钥无法导入此密钥数据库。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageImportSummary.cpp" line="174"/>
        <source>The key package could not be imported.</source>
        <translation>无法导入密钥包。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageImportSummary.cpp" line="179"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="186"/>
        <source>Status</source>
        <translation>状态</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageImportSummary.cpp" line="194"/>
        <source>New, with private key</source>
        <translation>新建，含私钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageImportSummary.cpp" line="195"/>
        <source>New</source>
        <translation>新建</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageImportSummary.cpp" line="197"/>
        <source>Adds the private key</source>
        <translation>添加私钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageImportSummary.cpp" line="201"/>
        <source>Already here</source>
        <translation>已存在</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageImportSummary.cpp" line="215"/>
        <source>The package holds 1 key; it is ticked.</source>
        <translation>该密钥包包含 1 个密钥；已勾选。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageImportSummary.cpp" line="216"/>
        <source>The package holds 1 key; it is not ticked.</source>
        <translation>该密钥包包含 1 个密钥；未勾选。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageImportSummary.cpp" line="220"/>
        <source>%1 of %2 keys ticked.</source>
        <translation>%2 个密钥中已勾选 %1 个。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePage.cpp" line="66"/>
        <source>%1  ·  %2% used  ·  %3</source>
        <translation>%1  ·  %2% 已使用  ·  %3</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePage.cpp" line="72"/>
        <source>%1  ·  %2</source>
        <translation>%1  ·  %2</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FileTreeView.cpp" line="53"/>
        <source>%1 item(s)</source>
        <translation>%1 个项目</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="98"/>
        <source>Open Link</source>
        <translation>打开链接</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="99"/>
        <source>Could not open a web browser on this system.

The link has been copied to your clipboard:
%1</source>
        <translation>无法在此系统上打开网页浏览器。

链接已复制到剪贴板：
%1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="127"/>
        <source>Star GpgFrontend on GitHub</source>
        <translation>在 GitHub 上为 GpgFrontend 加星</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/help/AboutDialog.cpp" line="134"/>
        <source>GpgFrontend is free and open source. A star helps more people discover it and keeps the project moving forward.</source>
        <translation>GpgFrontend 是免费开源软件。一个星标能帮助更多人发现它，并推动项目持续发展。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/PassphraseStrength.cpp" line="76"/>
        <source>Very weak</source>
        <translation>极弱</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/PassphraseStrength.cpp" line="79"/>
        <source>Weak</source>
        <translation>弱</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/PassphraseStrength.cpp" line="82"/>
        <source>Fair</source>
        <translation>一般</translation>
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
        <translation>强</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardCardConverter.cpp" line="158"/>
        <source>Fully Valid</source>
        <translation>完全有效</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardCardConverter.cpp" line="160"/>
        <source>Valid (with Issues)</source>
        <translation>有效（存在问题）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardCardConverter.cpp" line="162"/>
        <source>Valid (Not Fully Trusted)</source>
        <translation>有效（未完全信任）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardCardConverter.cpp" line="164"/>
        <source>Invalid</source>
        <translation>无效</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardCardConverter.cpp" line="166"/>
        <source>Key Missing</source>
        <translation>密钥缺失</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardCardConverter.cpp" line="168"/>
        <source>Key Revoked</source>
        <translation>密钥已吊销</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardCardConverter.cpp" line="170"/>
        <source>Signature Expired</source>
        <translation>签名已过期</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardCardConverter.cpp" line="172"/>
        <source>Key Expired</source>
        <translation>密钥已过期</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardCardConverter.cpp" line="174"/>
        <source>Verification Error</source>
        <translation>验证错误</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardCardConverter.cpp" line="176"/>
        <source>Key Not Authorized</source>
        <translation>密钥未获授权</translation>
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
        <translation>签署人</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardCardConverter.cpp" line="186"/>
        <location filename="../../../../src/ui/function/InfoBoardCardConverter.cpp" line="209"/>
        <location filename="../../../../src/ui/function/InfoBoardCardConverter.cpp" line="256"/>
        <source>Fingerprint</source>
        <translation>指纹</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="56"/>
        <source>1 key</source>
        <translation>1 个密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="56"/>
        <source>%1 keys</source>
        <translation>%1 个密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="64"/>
        <location filename="../../../../src/ui/dialog/profile/ProfileExportSummary.cpp" line="152"/>
        <source>Contents</source>
        <translation>内容</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="66"/>
        <source>Location</source>
        <translation>位置</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="180"/>
        <source>There are no keys to export.</source>
        <translation>没有可导出的密钥。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="182"/>
        <source>Choose a PIN to protect the key file.</source>
        <translation>选择 PIN 以保护密钥文件。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="184"/>
        <source>Choose where to save the key file.</source>
        <translation>选择密钥文件的保存位置。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="186"/>
        <source>Enter a package name. It cannot contain / \ : * ? &quot; &lt; &gt; | or end with a dot or a space.</source>
        <translation>请输入密钥包名称。名称不能包含 / \ : * ? &quot; &lt; &gt; |，也不能以点或空格结尾。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="190"/>
        <source>Choose where to save the key package.</source>
        <translation>选择密钥包的保存位置。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="192"/>
        <source>This folder cannot be written to. Choose another.</source>
        <translation>无法写入此文件夹。请选择其他文件夹。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="194"/>
        <source>The key package and the key file would be the same file. Choose a different name or location for one of them.</source>
        <translation>密钥包和密钥文件将是同一个文件。请为其中一个选择不同的名称或位置。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="205"/>
        <source>1 key selected</source>
        <translation>已选择 1 个密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="206"/>
        <source>%1 keys selected</source>
        <translation>已选择 %1 个密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="209"/>
        <source>%1, none with a private key.</source>
        <translation>%1，均无私钥。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="213"/>
        <source>%1, with its private key.</source>
        <translation>%1，带有私钥。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="214"/>
        <source>%1, all with a private key.</source>
        <translation>%1，均带有私钥。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="216"/>
        <source>%1, %2 with a private key.</source>
        <translation>%1，其中 %2 个带有私钥。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="224"/>
        <source>None of the selected keys has a private key, so only public keys can be exported.</source>
        <translation>所选密钥均无私钥，因此只能导出公钥。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="230"/>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageImportSummary.cpp" line="178"/>
        <location filename="../../../../src/ui/function/InfoBoardCardConverter.cpp" line="189"/>
        <location filename="../../../../src/ui/function/InfoBoardCardConverter.cpp" line="212"/>
        <source>Key ID</source>
        <translation>密钥 ID</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="230"/>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageImportSummary.cpp" line="178"/>
        <source>Email</source>
        <translation>电子邮件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="231"/>
        <source>Exported</source>
        <translation>已导出</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="243"/>
        <source>Left out: no private key</source>
        <translation>未包含：无私钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="246"/>
        <source>Public and private</source>
        <translation>公钥和私钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="248"/>
        <source>Public</source>
        <translation>公钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="266"/>
        <source>Private keys</source>
        <translation>私钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="268"/>
        <source>Not included</source>
        <translation>未包含</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="275"/>
        <source>Key file protected by your PIN</source>
        <translation>密钥文件受您的 PIN 保护</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="276"/>
        <source>Not set up yet</source>
        <translation>尚未设置</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="280"/>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="300"/>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageImportSummary.cpp" line="235"/>
        <source>Key package</source>
        <translation>密钥包</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="281"/>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="288"/>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageImportSummary.cpp" line="228"/>
        <source>Not chosen yet</source>
        <translation>尚未选择</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="286"/>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="303"/>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageImportSummary.cpp" line="236"/>
        <source>Key file</source>
        <translation>密钥文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="305"/>
        <source>Needed with the PIN to import the package.</source>
        <translation>导入密钥包时需要配合 PIN 使用。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="311"/>
        <source>The keys are encrypted with a random 256-character passphrase (XChaCha20-Poly1305). That passphrase is sealed with your PIN (Argon2id) and written to the key file. Importing needs the package, the key file and the PIN.</source>
        <translation>密钥使用随机生成的 256 字符口令（XChaCha20-Poly1305）加密。该口令由您的 PIN（Argon2id）封装，并写入密钥文件。导入时需要密钥包、密钥文件和 PIN。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardCardConverter.cpp" line="196"/>
        <location filename="../../../../src/ui/function/InfoBoardCardConverter.cpp" line="216"/>
        <source>Algorithm</source>
        <translation>算法</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardCardConverter.cpp" line="199"/>
        <source>Signed</source>
        <translation>已签名</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardCardConverter.cpp" line="207"/>
        <location filename="../../../../src/ui/function/InfoBoardReport.cpp" line="657"/>
        <source>Recipient</source>
        <translation>接收者</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardCardConverter.cpp" line="215"/>
        <source>Primary Key Algorithm</source>
        <translation>主密钥算法</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardCardConverter.cpp" line="231"/>
        <source>Signature · %1</source>
        <translation>签名 · %1</translation>
    </message>
    <message>
        <source>Input Material Hash</source>
        <translation type="vanished">输入数据哈希</translation>
    </message>
    <message>
        <source>SHA-256</source>
        <translation type="vanished">SHA-256</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardCardConverter.cpp" line="244"/>
        <source>Signature Created</source>
        <translation>签名创建</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardCardConverter.cpp" line="247"/>
        <source>Mode</source>
        <translation>模式</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardCardConverter.cpp" line="254"/>
        <source>Invalid Signer</source>
        <translation>无效签署人</translation>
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
        <translation>消息元数据</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="140"/>
        <source>Open a Profile File</source>
        <translation>打开配置文件文件</translation>
    </message>
    <message>
        <source>This file is protected by a passphrase. Enter it to read what is inside.</source>
        <translation type="vanished">此文件受口令保护。请输入口令以读取其内容。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="143"/>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="224"/>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="661"/>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="673"/>
        <source>Open</source>
        <translation>打开</translation>
    </message>
    <message>
        <source>Nothing in this file can be read until the passphrase opens it.</source>
        <translation type="vanished">在口令打开此文件之前，无法读取其中的任何内容。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="154"/>
        <source>Protect This Profile File</source>
        <translation>保护此配置文件</translation>
    </message>
    <message>
        <source>This is the passphrase the file will be sealed with from now on. If you enter a different one, the old one will no longer open it.</source>
        <translation type="vanished">从现在起，此文件将使用此口令进行密封。如果您输入不同的口令，旧口令将无法再打开它。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileExportSummary.cpp" line="156"/>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="157"/>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="201"/>
        <source>Save</source>
        <translation>保存</translation>
    </message>
    <message>
        <source>Keep this passphrase. The file cannot be opened without it.</source>
        <translation type="vanished">请牢记此口令。没有它，文件无法打开。</translation>
    </message>
    <message>
        <source>If you lose this passphrase, this file can never be opened again. There is no recovery.</source>
        <translation type="vanished">如果您丢失此口令，此文件将永远无法再次打开。无法恢复。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/controller/ModuleMeta.cpp" line="100"/>
        <location filename="../../../../src/ui/dialog/profile/ProfileExportSummary.cpp" line="243"/>
        <location filename="../../../../src/ui/dialog/profile/ProfilePackageMeta.cpp" line="54"/>
        <location filename="../../../../src/ui/dialog/profile/ProfilePackageMeta.cpp" line="120"/>
        <location filename="../../../../src/ui/function/InfoBoardCardConverter.cpp" line="276"/>
        <source>File</source>
        <translation>文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileExportSummary.cpp" line="246"/>
        <location filename="../../../../src/ui/dialog/profile/ProfilePackageMeta.cpp" line="57"/>
        <location filename="../../../../src/ui/dialog/profile/ProfilePackageMeta.cpp" line="123"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="186"/>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="193"/>
        <source>Folder</source>
        <translation>文件夹</translation>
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
        <translation>修改时间</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="68"/>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="274"/>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="368"/>
        <location filename="../../../../src/ui/dialog/profile/ProfileExportSummary.cpp" line="154"/>
        <location filename="../../../../src/ui/dialog/profile/ProfileExportSummary.cpp" line="223"/>
        <location filename="../../../../src/ui/dialog/profile/ProfilePackageMeta.cpp" line="80"/>
        <source>Protection</source>
        <translation>保护</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfilePackageMeta.cpp" line="81"/>
        <source>Not sealed</source>
        <translation>未密封</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfilePackageMeta.cpp" line="82"/>
        <source>Anyone holding this file can read what is in it.</source>
        <translation>任何持有此文件的人都可以读取其中的内容。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfilePackageMeta.cpp" line="89"/>
        <source>Created</source>
        <translation>创建时间</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfilePackageMeta.cpp" line="96"/>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="190"/>
        <source>Written by</source>
        <translation>写入者</translation>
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
        <translation>GpgFrontend %1（开发版）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfilePackageMeta.cpp" line="109"/>
        <source>From the file&apos;s header (unverified)</source>
        <translation>来自文件头（未验证）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfilePackageMeta.cpp" line="133"/>
        <source>Free space</source>
        <translation>可用空间</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="142"/>
        <source>Enter the passphrase that opens this file.</source>
        <translation>输入打开此文件所需的口令。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="156"/>
        <source>Choose the passphrase this file will be sealed with.</source>
        <translation>选择用于密封此文件的口令。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="161"/>
        <source>A different passphrase replaces the old one, which will no longer open this file.</source>
        <translation>不同的口令会替换旧口令，旧口令将无法再打开此文件。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="164"/>
        <source>If you lose this passphrase, this file can never be opened again.</source>
        <translation>如果您丢失此口令，此文件将永远无法再次打开。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="40"/>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="340"/>
        <source>Identity</source>
        <translation>身份</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="42"/>
        <source>Key Type</source>
        <translation>密钥类型</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="44"/>
        <source>Validity &amp; Protection</source>
        <translation>有效性与保护</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="46"/>
        <source>Review</source>
        <translation>复核</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="48"/>
        <source>Key Details</source>
        <translation>密钥详情</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="78"/>
        <location filename="../../../../src/ui/function/UidPattern.cpp" line="219"/>
        <source>Must not contain &apos;(&apos;, &apos;)&apos;, &apos;&lt;&apos;, &apos;&gt;&apos; or control characters.</source>
        <translation>不得包含 &apos;(&apos;、&apos;)&apos;、&apos;&lt;&apos;, &apos;&gt;&apos; 或控制字符。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="83"/>
        <source>A name is required.</source>
        <translation>名称是必填项。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="90"/>
        <source>This is not a valid email address.</source>
        <translation>这不是有效的电子邮件地址。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="148"/>
        <source>Modern</source>
        <translation>现代</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="150"/>
        <source>Compatibility</source>
        <translation>兼容性</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="152"/>
        <source>Hybrid encryption</source>
        <translation>混合加密</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="160"/>
        <source>Small, fast keys for signing and encryption, understood by all current OpenPGP software.</source>
        <translation>小型、快速的密钥，用于签名和加密，可被所有当前 OpenPGP 软件识别。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="164"/>
        <source>For older systems and software that accept only RSA. Larger and slower to use.</source>
        <translation>适用于仅接受 RSA 的旧系统和软件。密钥更大，使用更慢。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="171"/>
        <source>Encryption to you is also protected against future quantum computers; signatures still use Ed25519. Only recent software with ML-KEM support can encrypt to this key.</source>
        <translation>对您进行加密也受到针对未来量子计算机的保护；签名仍使用 Ed25519。只有支持 ML-KEM 的较新软件才能加密到此密钥。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="184"/>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="267"/>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="310"/>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="359"/>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="371"/>
        <source>None</source>
        <translation>无</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="265"/>
        <source>%1, the primary key</source>
        <translation>%1（主密钥）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="273"/>
        <source>Primary key %1, subkey %2</source>
        <translation>主密钥 %1，子密钥 %2</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="306"/>
        <source>Certify</source>
        <translation>认证</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="307"/>
        <source>Sign</source>
        <translation>签名</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="309"/>
        <source>Authenticate</source>
        <translation>身份验证</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="341"/>
        <source>User ID</source>
        <translation>用户 ID</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="343"/>
        <source>Key</source>
        <translation>密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="345"/>
        <location filename="../../../../src/ui/function/KeyGenProfile.cpp" line="371"/>
        <source>Custom</source>
        <translation>自定义</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="346"/>
        <source>Primary key</source>
        <translation>主密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="348"/>
        <source>Primary key usage</source>
        <translation>主密钥用法</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="349"/>
        <source>Primary key expires</source>
        <translation>主密钥过期</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="353"/>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="359"/>
        <source>Subkey</source>
        <translation>子密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="355"/>
        <source>Subkey usage</source>
        <translation>子密钥用法</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="356"/>
        <source>Subkey expires</source>
        <translation>子密钥过期</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="363"/>
        <source>Key format</source>
        <translation>密钥格式</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="364"/>
        <source>v6 (Modern)</source>
        <translation>v6（现代）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="365"/>
        <source>v4 (Compatible)</source>
        <translation>v4（兼容）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="370"/>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="169"/>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="170"/>
        <source>Passphrase</source>
        <translation>口令</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="372"/>
        <source>Asked for when generating</source>
        <translation>生成时询问</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="375"/>
        <source>Anyone who obtains the secret key file can use it without a passphrase.</source>
        <translation>任何获得私钥文件的人无需口令即可使用。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="171"/>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="210"/>
        <source>Repeat</source>
        <translation>重复</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="172"/>
        <source>Show passphrase</source>
        <translation>显示口令</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="173"/>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="212"/>
        <source>Strength</source>
        <translation>强度</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="176"/>
        <source>The passphrase must be at least %1 characters.</source>
        <translation>口令长度至少为 %1 个字符。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="177"/>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="217"/>
        <source>The two entries do not match.</source>
        <translation>两次输入不匹配。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="194"/>
        <source>Import Key Package</source>
        <translation>导入密钥包</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="195"/>
        <source>Enter the PIN that opens this key file.</source>
        <translation>输入用于打开此密钥文件的 PIN。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="198"/>
        <source>Protect This Key Package</source>
        <translation>保护此密钥包</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="200"/>
        <source>Choose the PIN that will seal the package&apos;s key file.</source>
        <translation>选择用于封装密钥包密钥文件的 PIN。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="203"/>
        <source>Use at least %1 characters.</source>
        <translation>至少使用 %1 个字符。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="204"/>
        <source>If you lose this PIN, the key package can never be opened again.</source>
        <translation>如果丢失此 PIN，密钥包的密钥文件将永远无法再次打开。</translation>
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
        <translation>显示 PIN</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="213"/>
        <source>Generate a strong PIN</source>
        <translation>生成强 PIN</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="216"/>
        <source>The PIN must be at least %1 characters.</source>
        <translation>PIN 必须至少包含 %1 个字符。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardCardConverter.cpp" line="277"/>
        <source>Cipher</source>
        <translation>加密算法</translation>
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
        <translation>已保护</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardCardConverter.cpp" line="284"/>
        <source>Not Protected (unsafe)</source>
        <translation>未受保护（不安全）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="308"/>
        <source>Encrypt</source>
        <translation>加密</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardCardConverter.cpp" line="292"/>
        <source>Encryption Recipient</source>
        <translation>加密接收者</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardCardConverter.cpp" line="303"/>
        <source>Decryption Recipient</source>
        <translation>解密接收者</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenerateHelper.cpp" line="228"/>
        <source>ECC</source>
        <translation>ECC</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenerateHelper.cpp" line="235"/>
        <source>Post-Quantum</source>
        <translation>后量子</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenerateHelper.cpp" line="315"/>
        <source>Generating</source>
        <translation>正在生成</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenerateHelper.cpp" line="321"/>
        <source>Error</source>
        <translation>错误</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenerateHelper.cpp" line="322"/>
        <source>Unknown error occurred</source>
        <translation>发生未知错误</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenerateHelper.cpp" line="342"/>
        <source>The key for %1 was generated.</source>
        <translation>已生成 %1 的密钥。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenerateHelper.cpp" line="346"/>
        <source>Fingerprint: %1</source>
        <translation>指纹：%1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenerateHelper.cpp" line="350"/>
        <source>Key Generated</source>
        <translation>密钥已生成</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenerateHelper.cpp" line="374"/>
        <source>The default key generation profile cannot be generated in this key database. Choose another one in Settings, under Key Generation.</source>
        <translation>默认密钥生成配置文件无法在此密钥数据库中生成。请在“设置”的“密钥生成”下选择其他配置文件。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenerateHelper.cpp" line="378"/>
        <source>The user ID pattern in Settings, under Key Generation, does not make a valid user ID.</source>
        <translation>“设置”中“密钥生成”下的用户 ID 模式无法生成有效的用户 ID。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenerateHelper.cpp" line="385"/>
        <source>Quick Generate Key</source>
        <translation>快速生成密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenerateHelper.cpp" line="387"/>
        <source>Do you want to generate the key step by step instead?</source>
        <translation>是否改为逐步生成密钥？</translation>
    </message>
    <message>
        <location filename="../../../../src/core/profile/ProfileSecureKeyManager.cpp" line="550"/>
        <source>The secure key could not be encrypted, so it was not saved to disk.</source>
        <translation>安全密钥无法加密，因此未保存到磁盘。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/SecurityDisplayNames.cpp" line="39"/>
        <source>Standard</source>
        <translation>标准</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/SecurityDisplayNames.cpp" line="41"/>
        <source>Enhanced</source>
        <translation>增强</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/SecurityDisplayNames.cpp" line="45"/>
        <source>Maximum</source>
        <translation>最大</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/SecurityDisplayNames.cpp" line="54"/>
        <source>System keychain</source>
        <translation>系统钥匙链</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/SecurityDisplayNames.cpp" line="56"/>
        <source>PIN at startup</source>
        <translation>启动时输入PIN</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/SecurityDisplayNames.cpp" line="60"/>
        <source>No extra protection</source>
        <translation>无额外保护</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/FilePathBar.cpp" line="90"/>
        <source>Home</source>
        <translation>家目录</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="96"/>
        <source>The new window could not be started.</source>
        <translation>无法启动新窗口。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="104"/>
        <source>Name This Profile</source>
        <translation>命名此配置文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="105"/>
        <source>What should this profile be called on this computer?</source>
        <translation>此计算机上应如何称呼此配置文件？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="129"/>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="149"/>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="167"/>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="176"/>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="705"/>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="727"/>
        <source>Cannot Import Profile</source>
        <translation>无法导入配置文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="150"/>
        <source>This profile was made by a newer version of GpgFrontend (%1).</source>
        <translation>此配置文件由更新版本的 GpgFrontend (%1) 创建。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="344"/>
        <location filename="../../../../src/ui/dialog/profile/ProfileExportSummary.cpp" line="211"/>
        <location filename="../../../../src/ui/function/GuiProfileLoaderDelegate.cpp" line="174"/>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="188"/>
        <source>Profile</source>
        <translation>配置文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="194"/>
        <source>Workspace files</source>
        <translation>工作区文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="267"/>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="196"/>
        <source>Included</source>
        <translation>已包含</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="197"/>
        <source>None in the file</source>
        <translation>文件中没有</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageExportSummary.cpp" line="263"/>
        <location filename="../../../../src/ui/dialog/import_export/KeyPackageImportSummary.cpp" line="55"/>
        <location filename="../../../../src/ui/dialog/profile/ProfileCreateSummary.cpp" line="40"/>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="206"/>
        <source>Keys</source>
        <translation>密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="209"/>
        <source>&quot;%1&quot; is unavailable</source>
        <translation>“%1” 不可用。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="211"/>
        <source>It pointed at keys kept outside the profile, which do not travel. Point it somewhere on this computer to use it.</source>
        <translation>它指向配置文件外部的密钥，这些密钥不会随配置文件移动。要使用它，请将其指向此计算机上的某个位置。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="219"/>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="786"/>
        <source>&quot;%1&quot; is ready.</source>
        <translation>“%1” 已就绪。</translation>
    </message>
    <message>
        <source>The file did not carry any workspace files.</source>
        <translation type="vanished">该文件不包含任何工作区文件。</translation>
    </message>
    <message>
        <source>&quot;%1&quot; pointed at keys kept outside the profile, which do not travel. It will show as unavailable until you point it somewhere on this computer.</source>
        <translation type="vanished">“%1” 指向配置文件外部的密钥，这些密钥不会随配置文件移动。在您将其指向此计算机上的某个位置之前，它将显示为不可用。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="218"/>
        <source>Profile Imported</source>
        <translation>配置文件已导入</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="221"/>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="787"/>
        <source>Open it now? It opens in a new window.</source>
        <translation>立即打开？它将在新窗口中打开。</translation>
    </message>
    <message>
        <source>made %1</source>
        <translation type="vanished">由 %1 创建</translation>
    </message>
    <message>
        <source>by GpgFrontend %1</source>
        <translation type="vanished">由 GpgFrontend %1 创建</translation>
    </message>
    <message>
        <source>by a development build of GpgFrontend %1</source>
        <translation type="vanished">由 GpgFrontend %1 的开发版本创建</translation>
    </message>
    <message>
        <source>The file says it was %1.</source>
        <translation type="vanished">文件声称其 %1。</translation>
    </message>
    <message>
        <source>That comes from the file&apos;s unencrypted header, which anyone holding the file can change. Nothing is confirmed until the passphrase opens it.</source>
        <translation type="vanished">该信息来自文件未加密的头部，任何持有文件的人均可修改。在口令解锁之前，无法确认任何内容。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="225"/>
        <source>Not Now</source>
        <translation>暂不</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="272"/>
        <source>GpgFrontend Profile File</source>
        <translation>GpgFrontend 配置文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyDatabaseDisplayNames.cpp" line="95"/>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="347"/>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="364"/>
        <source>Default</source>
        <translation>默认</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="349"/>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="366"/>
        <source>Portable</source>
        <translation>便携</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="351"/>
        <source>From a package</source>
        <translation>从包中</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="353"/>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="368"/>
        <source>Temporary</source>
        <translation>临时</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="355"/>
        <source>Local</source>
        <translation>本地</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="410"/>
        <source>This file is no longer there:</source>
        <translation>该文件已不存在：</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="419"/>
        <source>This window is already using that profile.</source>
        <translation>此窗口已在使用该配置文件。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="429"/>
        <source>There is no profile called &quot;%1&quot;.</source>
        <translation>没有名为&quot;%1&quot;的配置文件。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="448"/>
        <source>&quot;%1&quot; is open in another window (process %2 on %3).</source>
        <translation>&quot;%1&quot;已在另一个窗口中打开（进程%2在%3上）。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="453"/>
        <source>&quot;%1&quot; is open in another window.</source>
        <translation>&quot;%1&quot;已在另一个窗口中打开。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="485"/>
        <source>Save Changes?</source>
        <translation>保存更改？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="486"/>
        <source>This profile was opened from a file. It is not kept on this computer, and the copy it is running from is about to be deleted.</source>
        <translation>此配置文件是从文件打开的。它未保存在此计算机上，且正在运行的副本即将被删除。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="491"/>
        <source>Anything you changed is lost unless it is written back into that file.</source>
        <translation>除非将更改写回该文件，否则您所做的任何更改都将丢失。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="496"/>
        <source>Save Changes</source>
        <translation>保存更改</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="498"/>
        <source>Discard</source>
        <translation>放弃</translation>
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
        <translation>销毁临时配置文件？</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="815"/>
        <source>Everything in this temporary profile will be destroyed: its keys, settings and files.</source>
        <translation>此临时配置文件中的所有内容都将被销毁：其密钥、设置和文件。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="818"/>
        <source>To keep it, choose Cancel and use Profiles &gt; Export This Profile first.</source>
        <translation>若要保留它，请选择“取消”，并先使用“配置文件 &gt; 导出此配置文件”。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="821"/>
        <source>Destroy and Close</source>
        <translation>销毁并关闭</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="836"/>
        <source>Restart Not Possible</source>
        <translation>无法重启</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="838"/>
        <source>These changes need GpgFrontend to restart, and restarting would destroy this temporary profile.</source>
        <translation>这些更改需要重启 GpgFrontend，而重启将销毁此临时配置文件。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="842"/>
        <source>They can&apos;t be applied in a temporary profile.</source>
        <translation>它们无法在临时配置文件中应用。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="843"/>
        <source>Pages with changes that need this: %1.

Undo those changes, or choose Cancel to discard everything you changed in this dialog.</source>
        <translation>包含需要此操作的更改的页面：%1。

请撤销这些更改，或选择“取消”以放弃您在此对话框中更改的所有内容。</translation>
    </message>
    <message>
        <source>Enter the passphrase to protect this file with:</source>
        <translation type="vanished">输入用于保护此文件的口令:</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="585"/>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="607"/>
        <source>Cannot Save Changes</source>
        <translation>无法保存更改</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="586"/>
        <source>The application key is not available, so the profile could not be packed.</source>
        <translation>应用程序密钥不可用，因此无法打包配置文件。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="594"/>
        <source>Saving Profile</source>
        <translation>正在保存配置文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="650"/>
        <source>&quot;%1&quot; is a profile file. Choose what to do with it.</source>
        <translation>“%1” 是一个配置文件。请选择如何处理它。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="660"/>
        <source>What happens next</source>
        <translation>接下来会发生什么</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="662"/>
        <source>Work in the file itself</source>
        <translation>直接在文件本身中工作</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="663"/>
        <source>Nothing is kept on this computer. What you change is written back into the file.</source>
        <translation>此计算机上不会保留任何内容。您所做的更改将写回文件。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="667"/>
        <source>Copy it into a profile kept here</source>
        <translation>将其复制到保存在此处的配置文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="668"/>
        <source>The copy lives on this computer from then on, and the file is not used again.</source>
        <translation>此后，副本将保留在此计算机上，该文件将不再使用。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="688"/>
        <source>Import Profile File</source>
        <translation>导入配置文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="728"/>
        <source>A temporary folder could not be made.</source>
        <translation>无法创建临时文件夹。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="735"/>
        <source>Reading Profile</source>
        <translation>正在读取配置文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="759"/>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="775"/>
        <source>Cannot Create Profile</source>
        <translation>无法创建配置文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="168"/>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="760"/>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="776"/>
        <source>The profile could not be created.</source>
        <translation>无法创建配置文件。</translation>
    </message>
    <message>
        <source>It is sealed with a passphrase, which is asked for once you choose.</source>
        <translation type="vanished">它已使用口令密封，选择后即会要求输入口令。</translation>
    </message>
    <message>
        <source>It is not sealed with a passphrase: anyone holding it can read what is in it.</source>
        <translation type="vanished">它未使用口令密封：任何持有文件的人均可读取其内容。</translation>
    </message>
    <message>
        <source>Open it to work in it directly and leave it a file, with nothing kept on this computer. Import it to copy it into a profile kept here, after which the file is not used again.</source>
        <translation type="vanished">直接打开以在其中操作并保留为文件，不在本计算机上保留任何内容。导入以将其复制到本地保存的配置文件中，之后不再使用该文件。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="649"/>
        <source>Open Profile File</source>
        <translation>打开配置文件</translation>
    </message>
    <message>
        <source>&quot;%1&quot; is a profile file.</source>
        <translation type="vanished">“%1”是一个配置文件。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/SecretPrompt.cpp" line="196"/>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="666"/>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="675"/>
        <source>Import</source>
        <translation>导入</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/ProfileController.cpp" line="785"/>
        <source>Profile Created</source>
        <translation>配置文件已创建</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/AppKeyPinDialog.cpp" line="158"/>
        <source>That passphrase did not open this file. Try again.</source>
        <translation>该口令无法打开此文件。请重试。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileCreateSummary.cpp" line="42"/>
        <location filename="../../../../src/ui/dialog/profile/ProfileExportSummary.cpp" line="46"/>
        <source>Settings</source>
        <translation>设置</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileCreateSummary.cpp" line="72"/>
        <source>Starts empty. Its keys are exported with the profile as one file.</source>
        <translation>初始为空。其密钥会随配置文件一起导出为单个文件。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileCreateSummary.cpp" line="80"/>
        <source>Your existing keys in the GnuPG home directory, shared with other programs. Not carried in a profile file.</source>
        <translation>GnuPG 主目录中现有的密钥，与其他程序共享。不会包含在配置文件中。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileCreateSummary.cpp" line="83"/>
        <source>Shared with the other profiles on this computer that use it. Not carried in a profile file.</source>
        <translation>与此计算机上使用它的其他配置文件共享。不会包含在配置文件中。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileExportSummary.cpp" line="50"/>
        <source>Saved state, key groups and categories</source>
        <translation>已保存的状态、密钥组和分类</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileExportSummary.cpp" line="58"/>
        <source>This profile&apos;s own key</source>
        <translation>此配置文件自身的密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileExportSummary.cpp" line="62"/>
        <source>Keys stored inside this profile</source>
        <translation>存储在此配置文件中的密钥</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileExportSummary.cpp" line="65"/>
        <source>My workspace files</source>
        <translation>我的工作区文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileExportSummary.cpp" line="143"/>
        <source>Encrypted with XChaCha20-Poly1305, using a key derived from your passphrase with Argon2id. The system keychain is not used, so the file opens on any computer.</source>
        <translation>使用 XChaCha20-Poly1305 加密，密钥由你的口令经 Argon2id 派生。不使用系统钥匙链，因此该文件可在任何计算机上打开。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileExportSummary.cpp" line="181"/>
        <source>Settings, keys, this profile&apos;s own key and workspace files, %1 before compression.</source>
        <translation>设置、密钥、此配置文件自身的密钥和工作区文件，压缩前为 %1。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileExportSummary.cpp" line="183"/>
        <source>Settings, keys and this profile&apos;s own key, %1 before compression.</source>
        <translation>设置、密钥和此配置文件自身的密钥，压缩前为 %1。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileExportSummary.cpp" line="200"/>
        <source>Include workspace files (%1)</source>
        <translation>包含工作区文件（%1）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileExportSummary.cpp" line="203"/>
        <source>No workspace files to include</source>
        <translation>没有可包含的工作区文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileExportSummary.cpp" line="215"/>
        <source>%1, including workspace files</source>
        <translation>%1，包含工作区文件</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileExportSummary.cpp" line="218"/>
        <source>Before compression.</source>
        <translation>压缩前。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileExportSummary.cpp" line="225"/>
        <source>Encrypted with your passphrase</source>
        <translation>已使用你的口令加密</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileExportSummary.cpp" line="226"/>
        <source>No passphrase chosen yet</source>
        <translation>尚未选择口令</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileExportSummary.cpp" line="236"/>
        <source>%1 free on this drive</source>
        <translation>此驱动器上有 %1 可用空间</translation>
    </message>
    <message>
        <source>Writes %1: keys, settings and workspace files, about %2 before compression.</source>
        <translation type="vanished">写入 %1：密钥、设置和工作区文件，压缩前约为 %2。</translation>
    </message>
    <message>
        <source>Writes %1: keys and settings, about %2 before compression.</source>
        <translation type="vanished">写入 %1：密钥和设置，压缩前约为 %2。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileExportSummary.cpp" line="124"/>
        <source>Total</source>
        <translation>总计</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileExportSummary.cpp" line="133"/>
        <source>Never included: logs, modules, and keys kept elsewhere.</source>
        <translation>绝不包含：日志、模块和存储在其他位置的密钥。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileExportSummary.cpp" line="135"/>
        <source>Keys kept outside this profile, such as the system GnuPG keyring, stay where they are.</source>
        <translation>保存在此配置文件之外的密钥（如系统 GnuPG 密钥环）将保留在原处。</translation>
    </message>
    <message>
        <source>Key derivation</source>
        <translation type="vanished">密钥派生</translation>
    </message>
    <message>
        <source>Argon2id, from your passphrase</source>
        <translation type="vanished">Argon2id，由您的口令派生</translation>
    </message>
    <message>
        <source>Keychain</source>
        <translation type="vanished">钥匙链</translation>
    </message>
    <message>
        <source>Not used: the file has to open on another computer</source>
        <translation type="vanished">未使用：文件需要在另一台计算机上打开。</translation>
    </message>
    <message>
        <source>Anyone who gets this file can read your keys and everything in the profile, and can change it before you import it.</source>
        <translation type="vanished">获取此文件的任何人都可以读取您的密钥以及配置文件中的所有内容，并可以在您导入之前对其进行修改。</translation>
    </message>
    <message>
        <source>Anyone who gets this file can read your keys, everything in the profile, and your workspace files — including anything you meant to encrypt but had not yet.</source>
        <translation type="vanished">获取此文件的任何人都可以读取您的密钥、配置文件中的所有内容以及您的工作区文件——包括您打算加密但尚未加密的任何内容。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileExportSummary.cpp" line="101"/>
        <source>There may not be room for this where you are saving it. The file is compressed as it is written, so it may still fit.</source>
        <translation>您保存的位置可能没有足够空间。文件在写入时会进行压缩，因此可能仍能容纳。</translation>
    </message>
    <message>
        <source>A passphrase-protected file holding your keys, settings and workspace files — about %1 before compression — will be written to %2.</source>
        <translation type="vanished">一个受口令保护的文件，包含您的密钥、设置和工作区文件——压缩前约 %1——将被写入 %2。</translation>
    </message>
    <message>
        <source>A passphrase-protected file holding your keys and settings — about %1 before compression — will be written to %2.</source>
        <translation type="vanished">一个受口令保护的文件，包含您的密钥和设置——压缩前约 %1——将被写入 %2。</translation>
    </message>
    <message>
        <source>An unprotected file holding your keys, settings and workspace files — about %1 before compression — will be written to %2.</source>
        <translation type="vanished">一个未受保护的文件，包含您的密钥、设置和工作区文件——压缩前约 %1——将写入 %2。</translation>
    </message>
    <message>
        <source>An unprotected file holding your keys and settings — about %1 before compression — will be written to %2.</source>
        <translation type="vanished">一个未受保护的文件，包含您的密钥和设置——压缩前约 %1——将写入 %2。</translation>
    </message>
    <message>
        <source>This profile&apos;s own default key database</source>
        <translation type="vanished">此配置文件自身的默认密钥数据库</translation>
    </message>
    <message>
        <source>This computer&apos;s default key database</source>
        <translation type="vanished">此计算机的默认密钥数据库</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyDatabaseDisplayNames.cpp" line="45"/>
        <source>This profile&apos;s own built-in key database</source>
        <translation>此配置文件自有的内置密钥数据库</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyDatabaseDisplayNames.cpp" line="46"/>
        <source>This computer&apos;s built-in key database</source>
        <translation>此计算机的内置密钥数据库</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyDatabaseDisplayNames.cpp" line="48"/>
        <source>Kept inside your profile</source>
        <translation>保存在您的配置文件中</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyDatabaseDisplayNames.cpp" line="50"/>
        <source>On this computer only</source>
        <translation>仅此计算机</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyDatabaseDisplayNames.cpp" line="86"/>
        <source>Uses keys in the GnuPG home directory.</source>
        <translation>使用 GnuPG 主目录中的密钥。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyDatabaseDisplayNames.cpp" line="87"/>
        <source>Uses the rPGP key database at this location.</source>
        <translation>使用此位置的 rPGP 密钥数据库。</translation>
    </message>
    <message>
        <source>Channel %1</source>
        <translation type="vanished">通道 %1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/MetaListPanel.cpp" line="81"/>
        <source>These come from the file&apos;s unencrypted header, which anyone holding the file can change.</source>
        <translation>这些来自文件的未加密头部，任何持有该文件的人都可以更改。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/module/ModuleManager.cpp" line="173"/>
        <source>The module claims the ID %1, which belongs to a module that comes with GpgFrontend.</source>
        <translation>该模块声明了 ID %1，该 ID 属于 GpgFrontend 自带的模块。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/module/ModuleManager.cpp" line="204"/>
        <source>External modules are not supported on macOS: the system only loads code signed with this application&apos;s own Team ID.</source>
        <translation>macOS 不支持外部模块：系统仅加载使用本应用自身 Team ID 签名的代码。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/module/ModuleManager.cpp" line="219"/>
        <source>Waiting for you to trust the publisher key that signed it.</source>
        <translation>正在等待您信任为其签名的发布者密钥。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/module/ModuleManager.cpp" line="222"/>
        <source>Waiting for you to enable it.</source>
        <translation>正在等待您启用它。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/module/ModuleManager.cpp" line="249"/>
        <source>The module declares the ID %1 but is in a directory named %2 instead of %3.</source>
        <translation>该模块声明的 ID 为 %1，但其所在目录名为 %2，而非 %3。</translation>
    </message>
    <message>
        <location filename="../../../../src/core/module/ModuleManager.cpp" line="323"/>
        <source>This is not a module package.</source>
        <translation>这不是模块包。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyDatabaseRefresh.cpp" line="202"/>
        <source>Key databases updated.</source>
        <translation>密钥数据库已更新。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyDatabaseRefresh.cpp" line="208"/>
        <source>These key databases could not be opened: %1</source>
        <translation>无法打开以下密钥数据库：%1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyDatabaseRefresh.cpp" line="212"/>
        <source>The key databases in use are unchanged.</source>
        <translation>正在使用的密钥数据库未发生变化。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyDatabaseRefresh.cpp" line="216"/>
        <source>Key databases updated, with problems.</source>
        <translation>密钥数据库已更新，但存在问题。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyDatabaseRefresh.cpp" line="217"/>
        <source>Key database changes were not applied.</source>
        <translation>密钥数据库更改未应用。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyDatabaseRefresh.cpp" line="220"/>
        <source>Key Database Changes</source>
        <translation>密钥数据库更改</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyDatabaseRefresh.cpp" line="253"/>
        <source>%1 (key database no longer available)</source>
        <translation>%1（密钥数据库已不可用）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyDatabaseRefresh.cpp" line="281"/>
        <source>Applying key database changes...</source>
        <translation>正在应用密钥数据库更改...</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyDatabaseRefresh.cpp" line="289"/>
        <source>Applying Key Database Changes</source>
        <translation>正在应用密钥数据库更改</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="87"/>
        <source>Default: used when an operation does not explicitly select a key database.</source>
        <translation>默认：当操作未明确选择密钥数据库时使用。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/widgets/KeyList.cpp" line="109"/>
        <source>ID %1</source>
        <translation>ID %1</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileListSummary.cpp" line="49"/>
        <source>This window</source>
        <translation>此窗口</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileListSummary.cpp" line="52"/>
        <source>Not created yet</source>
        <translation>尚未创建</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/profile/ProfileListSummary.cpp" line="55"/>
        <source>Open in another window</source>
        <translation>在另一个窗口中打开</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/key_generate/KeyGenerateSummary.cpp" line="315"/>
        <location filename="../../../../src/ui/dialog/profile/ProfileListSummary.cpp" line="71"/>
        <location filename="../../../../src/ui/function/KeyGenProfile.cpp" line="453"/>
        <source>Never</source>
        <translation>从不</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="88"/>
        <source>8 random letters and digits, the same in every field</source>
        <translation>8 个随机字母和数字，每个字段都相同</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="89"/>
        <source>the first N of them, from 4 to 32</source>
        <translation>其中的前 N 个，N 从 4 到 32</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="90"/>
        <source>a random domain label</source>
        <translation>随机域名标签</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="91"/>
        <source>test, example or invalid</source>
        <translation>test、example 或 invalid</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="92"/>
        <source>today, as yyyyMMdd</source>
        <translation>今天，格式为 yyyyMMdd</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="94"/>
        <source>the date and time in any Qt format, e.g. yyyy-MM-dd or yyMMdd-HHmm</source>
        <translation>任意 Qt 格式的日期和时间，例如 yyyy-MM-dd 或 yyMMdd-HHmm</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="96"/>
        <source>the time of day, as HHmmss</source>
        <translation>一天中的时间，格式为 HHmmss</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="97"/>
        <source>seconds since 1970 (Unix time)</source>
        <translation>自 1970 年起的秒数（Unix 时间）</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="98"/>
        <source>the same, in milliseconds</source>
        <translation>同上，以毫秒为单位</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyGeneration.cpp" line="99"/>
        <source>a literal brace</source>
        <translation>字面量花括号</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenProfile.cpp" line="390"/>
        <source>Give the profile a name.</source>
        <translation>为配置文件命名。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenProfile.cpp" line="392"/>
        <source>The name can be at most %1 characters long.</source>
        <translation>名称最多可包含 %1 个字符。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenProfile.cpp" line="395"/>
        <source>&quot;Custom&quot; names the choice you have not saved; choose another name.</source>
        <translation>“自定义”表示尚未保存的选择；请选择其他名称。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenProfile.cpp" line="399"/>
        <source>Another profile already has this name.</source>
        <translation>另一个配置文件已使用此名称。</translation>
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
        <translation>1 个月</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenProfile.cpp" line="465"/>
        <source>%1 months</source>
        <translation>%1 个月</translation>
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
        <translation>未知占位符。请使用 {token}、{token:N}、{domain}、{tld}、{date}、{date:FORMAT}、{time}、{timestamp} 或 {timestamp:ms}。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/UidPattern.cpp" line="214"/>
        <source>A brace is not closed. Write {{ or }} for a literal brace.</source>
        <translation>花括号未闭合。要表示字面花括号，请写 {{ 或 }}。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/UidPattern.cpp" line="217"/>
        <source>The name must not be empty.</source>
        <translation>名称不能为空。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/UidPattern.cpp" line="222"/>
        <source>This does not make a valid email address.</source>
        <translation>这不能构成有效的电子邮件地址。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/dialog/settings/SettingsKeyDatabases.cpp" line="117"/>
        <source>This key database uses %1, which is not available. It was left as it is.</source>
        <translation>此密钥数据库使用 %1，但该后端不可用。已保持原样。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/InfoBoardCardConverter.cpp" line="173"/>
        <source>Valid</source>
        <translation>有效</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenerateHelper.cpp" line="333"/>
        <source>Subkey Not Added</source>
        <translation>子密钥未添加</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyGenerateHelper.cpp" line="334"/>
        <source>The key was created, but its subkey could not be added (%1). The key is in your keyring: add a subkey to it from its details, or delete it.</source>
        <translation>密钥已创建，但无法添加其子密钥（%1）。该密钥已在您的密钥环中：请从密钥详情中为其添加子密钥，或将其删除。</translation>
    </message>
    <message>
        <location filename="../../../../src/ui/function/KeyDatabaseRefresh.cpp" line="225"/>
        <source>Your key database settings were put back to match the key databases in use.</source>
        <translation>您的密钥数据库设置已恢复，以与正在使用的密钥数据库保持一致。</translation>
    </message>
</context>
<context>
    <name>QWizardPage</name>
    <message>
        <source>A simple, privacy-focused OpenPGP tool for text, files, and keys.</source>
        <translation type="vanished">一款简洁、注重隐私的 OpenPGP 工具，用于文本、文件和密钥。</translation>
    </message>
</context>
</TS>
