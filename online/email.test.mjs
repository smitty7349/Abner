import test from 'node:test';
import assert from 'node:assert/strict';
import {signInEmail,gameEmail,deliverEmail} from './convex/email.ts';

test('the shared email frame escapes text and keeps codes selectable',()=>{
  const mail=signInEmail('041209');
  for(const body of [mail.html,mail.text]){
    assert.ok(body.includes('041209'));
    assert.ok(body.includes('10 minutes'));
    assert.ok(body.includes('Abner')&&body.includes('Empires'));
  }
  assert.ok(!mail.subject.includes('041209'));
  assert.equal(mail.html.match(/041209/g).length,1);
  assert.ok(!mail.html.includes('http'));
  assert.throws(()=>signInEmail('0123'));
  const regular=gameEmail({subject:'Update',preview:'<a>',heading:'<h1>',message:'A & B',detail:'Ready',footer:'Hello'});
  assert.ok(regular.html.includes('&lt;a&gt;')&&regular.html.includes('A &amp; B'));
  assert.ok(!regular.html.includes('class="digits"'));
});

test('email transport includes inline artwork and only reports success with a receipt',async t=>{
  process.env.RESEND_API_KEY=' test-key\n';
  process.env.SENDER_EMAIL=' sender@example.invalid\n';
  let status=403;
  const request=t.mock.method(globalThis,'fetch',async(_,{headers,body})=>{
    assert.equal(headers.Authorization,'Bearer test-key');
    const packet=JSON.parse(body);
    assert.equal(packet.from,'Abner Games <sender@example.invalid>');
    assert.ok(packet.html.includes('cid:'+packet.attachments[0].content_id));
    assert.ok(packet.attachments[0].content.length>1000);
    return new Response(status===202?'{"id":"accepted"}':'{}',{status});
  });
  t.mock.method(console,'error',()=>{});
  for(status of [403,200,202]){
    assert.equal(await deliverEmail('player@example.invalid',signInEmail('041209')),status===202);
  }
  assert.equal(request.mock.callCount(),3);
});
