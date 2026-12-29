// One frame for all transactional mail. Content stays readable with remote
// pictures disabled. Keep codes out of subjects, links and hidden previews.
import {art} from './banner.ts';

const brand = 'Abner Games';
const banner = 'cid:abner-games-v1';

type Message = {
  subject: string;
  preview: string;
  heading: string;
  message: string;
  code?: string;
  detail: string;
  footer: string;
};

function escape(value: string) {
  return value.replaceAll('&','&amp;').replaceAll('<','&lt;').replaceAll('>','&gt;')
    .replaceAll('"','&quot;').replaceAll("'",'&#39;');
}

export function gameEmail(content: Message) {
  const {subject, preview, heading, message, code, detail, footer} = content;
  if (/[\r\n]/.test(subject)) throw Error('Invalid mail subject');
  const text = [brand,heading,message,code,detail,footer].filter(Boolean).join('\n\n');
  const html = `<!doctype html>
<html lang="en"><head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<meta name="color-scheme" content="dark">
<meta name="supported-color-schemes" content="dark">
<title>${escape(subject)}</title>
<style>
body,table,td { margin:0; border-spacing:0; mso-table-lspace:0; mso-table-rspace:0 }
@media only screen and (max-width:500px) {
  .surround { padding:14px 8px!important }
  .content { padding:26px 18px 24px!important }
  .headline { font-size:31px!important; line-height:38px!important }
  .digits { font-size:34px!important; letter-spacing:6px!important; padding-left:6px!important }
  .note { padding:18px!important }
}
</style></head>
<body style="margin:0;padding:0;background:#06141c;color:#fdf7eb;font-family:Arial,Helvetica,sans-serif">
<div style="display:none;visibility:hidden;max-height:0;overflow:hidden;opacity:0;mso-hide:all">${escape(preview)}</div>
<table role="presentation" width="100%" border="0" cellspacing="0" cellpadding="0" bgcolor="#06141c">
<tr><td align="center" class="surround" style="padding:36px 12px">
<!--[if mso]><table role="presentation" width="600"><tr><td><![endif]-->
<table role="presentation" width="100%" border="0" cellspacing="0" cellpadding="0" bgcolor="#0f2832" style="max-width:600px;background:#0f2832;border-radius:14px;overflow:hidden">
<tr><td style="font-size:0;line-height:0">
<img alt="" src="${banner}" width="600" style="display:block;width:100%;max-width:600px;height:auto;border:0;border-radius:14px 14px 0 0">
</td></tr>
<tr><td class="content" align="center" style="padding:34px 42px 31px;text-align:center">
<p style="margin:0 0 12px;color:#ffcc78;font:bold 13px/18px Arial,Helvetica,sans-serif;letter-spacing:4px">ABNER GAMES</p>
<h1 class="headline" style="margin:0 0 12px;color:#fffaed;font:normal 40px/48px Georgia,'Times New Roman',serif">${escape(heading)}</h1>
<p style="margin:0;color:#dae8ed;font:16px/25px Arial,Helvetica,sans-serif">${escape(message)}</p>
${code ? `<table role="presentation" width="100%" border="0" cellspacing="0" cellpadding="0" style="max-width:358px;margin:0 auto">
<tr><td style="padding:24px 0 4px">
<table role="presentation" width="100%" border="0" cellspacing="0" cellpadding="0"><tr>
<td bgcolor="#ffd087" align="center" class="digits" dir="ltr" style="padding:16px 0 16px 10px;border-radius:8px;color:#102733;background:#ffd087;letter-spacing:10px;white-space:nowrap;font:bold 42px/50px 'Courier New',monospace">${escape(code)}</td>
</tr></table></td></tr></table>` : ''}
<p style="margin:15px 0 0;color:#b9dbdc;font:15px/23px Arial,Helvetica,sans-serif">${escape(detail)}</p>
</td></tr>
<tr><td align="center" class="note" style="text-align:center;border-top:1px solid #2b4750;padding:20px 35px 22px;color:#b4c8cf;font:14px/22px Arial,Helvetica,sans-serif">${escape(footer)}</td></tr>
</table>
<!--[if mso]></td></tr></table><![endif]-->
</td></tr></table></body></html>`;
  return {subject, text, html};
}

export const codeLifetime = 600;
export function signInEmail(otp: string) {
  if (!/^\d{6}$/.test(otp)) throw Error('Invalid sign-in code');
  return gameEmail({
    subject: 'Your Abner Games sign-in code',
    preview: 'Sign in to Abner or Empires. Your code expires in 10 minutes.',
    heading: 'Your sign-in code',
    message: 'Enter this code in your browser to play Abner or Empires.',
    code: otp,
    detail: 'Expires in ' + codeLifetime/60 + ' minutes. Keep this code private.',
    footer: 'Didn’t request a code? You can safely ignore this email.',
  });
}

function deliverySettings() {
  const key = process.env.RESEND_API_KEY?.trim();
  const sender = process.env.SENDER_EMAIL?.trim();
  return key && sender && !/\s/.test(key) && !/[\r\n]/.test(sender) ? {key,sender} : null;
}

export function mailConfigured() { return !!deliverySettings(); }

export async function deliverEmail(recipient: string, mail: ReturnType<typeof gameEmail>) {
  const config = deliverySettings();
  if (!config) return false;
  const {key,sender} = config;
  const res = await fetch('https://api.resend.com/emails', {
    method:'POST', headers:{Authorization:'Bearer '+key,'Content-Type':'application/json'},
    body:JSON.stringify({from:brand+' <'+sender+'>',to:[recipient],...mail,
      attachments:[{filename:'abner-games.jpg',content:art,content_id:'abner-games-v1',content_type:'image/jpeg'}]})
  });
  if (!res.ok) {
    console.error('Email delivery failed',res.status);
    return false;
  }
  const receipt = await res.json() as {id?:string};
  return !!receipt.id;
}
