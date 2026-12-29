// The campaign and battle clients share a single account. Nothing in this view
// is used to authorize orders or calculate results.
const games = {
  abner: {
    title: 'Abner', unit: 'points',
    maps: ['Rust Badlands', 'Verdant Delta', 'Compass Lake', 'Ember Rifts', 'Orchid Basin',
      'White Narrows', 'Mirror Salt', 'Crown Marsh', 'Whale Sound', 'Crescent Shelf', 'Foundry Locks', 'Starfall'],
  },
  empires: {
    title: 'Empires', unit: 'culture',
    maps: ['Classic', 'Large', 'Vast', 'Grand', 'Epic'],
  },
};
const outcomes = {win: 'Victory', loss: 'Defeat', draw: 'Draw'};
const number = new Intl.NumberFormat(undefined, {maximumFractionDigits: 1});
const date = new Intl.DateTimeFormat(undefined, {month: 'short', day: 'numeric', year: 'numeric'});

function element(tag, className, label) {
  const node = document.createElement(tag);
  node.className = className;
  if (label !== undefined) node.textContent = label;
  return node;
}

function recordCard(key, stats) {
  const game = games[key];
  const card = element('section', 'record-card');
  card.dataset.game = key;
  card.append(element('h3', '', game.title));
  const played = stats?.played || 0;
  const matches = played === 1 ? '1 match' : number.format(played) + ' matches';
  card.append(element('p', 'record-caption', matches));
  const totals = element('dl', 'record-totals');
  for (const [key, label] of [['wins', 'Wins'], ['losses', 'Losses'], ['draws', 'Draws']]) {
    const value = element('div', '');
    value.append(element('dt', '', label), element('dd', '', number.format(stats?.[key] || 0)));
    totals.append(value);
  }
  const best = played ? number.format(stats.bestScore) + ' ' + game.unit : '—';
  card.append(totals, element('p', 'record-best', 'Best finish  ·  ' + best));
  return card;
}

function resultRow(match) {
  const game = games[match.game];
  const row = element('li', 'record-row');
  const label = game.maps[match.map] || 'Map ' + (match.map + 1);
  const title = element('div', 'record-title');
  const result = element('strong', 'record-outcome', outcomes[match.outcome]);
  result.dataset.outcome = match.outcome;
  title.append(element('strong', '', game.title + ' · ' + label), result);
  const duration = match.game === 'abner'
    ? Math.floor(match.length / 60) + ':' + String(match.length % 60).padStart(2, '0')
    : number.format(match.length) + (match.length === 1 ? ' round' : ' rounds');
  const details = [date.format(match.finishedAt), duration, number.format(match.score) + ' ' + game.unit];
  if (match.players > match.humans) details.push(match.humans + ' human' + (match.humans === 1 ? '' : 's') + ' + ' + (match.players - match.humans) + ' AI');
  else details.push(match.players + ' players');
  row.append(title, element('p', 'record-caption', details.join('  ·  ')));
  return row;
}

const skills = [
  {key: 'logistics', name: 'Logistics', game: 'abner', resource: 'metal'},
  {key: 'industry', name: 'Industry', game: 'empires', resource: 'ore'},
  {key: 'commerce', name: 'Commerce', game: 'empires', resource: 'credits'},
];

// Keep controls in place as the private profile subscription refreshes.
// Only that subscription supplies XP, available points and skill ranks.
function careerPanel(panel, adapter) {
  panel.innerHTML = '<div class="career-line"><h3 id="career-title">Career</h3><strong class="career-total"></strong></div>' +
    '<progress max="100" aria-label="Progress to the next level"></progress>' +
    '<div class="career-line record-caption"><span class="career-next"></span>' +
    '<strong class="career-points"></strong></div>' +
    '<details><summary>How to earn XP</summary><p class="record-caption">' +
    'Finish a match with another human for 50 XP. A win adds 50 XP and a draw adds 25 XP. ' +
    'Solo and practice matches earn no XP. Every 100 XP earns a level and one skill point, up to 30 points.</p></details>' +
    '<div class="career-skills"></div><p class="career-status" role="status"></p>' +
    '<p class="record-caption">Each rank costs 1 point and adds 1%. Your ranks lock when you enter a room. ' +
    'Upgrades apply in the next room with <strong>Career bonuses</strong> enabled. This setting is off by default.</p>';
  const status = panel.querySelector('.career-status');
  const progress = panel.querySelector('progress');
  let career, pending;

  const rows = skills.map(skill => {
    const row = element('div', 'career-skill');
    row.dataset.game = skill.game;
    const label = element('div', 'career-label');
    const rank = element('span', 'career-rank');
    label.append(element('strong', '', skill.name), rank);
    const meter = element('div', 'career-meter');
    meter.setAttribute('aria-hidden', 'true');
    for (let i = 0; i < 10; i++) meter.append(element('span', ''));
    const benefit = element('p', 'record-caption');
    const train = element('button', 'career-train');
    train.type = 'button';
    train.onclick = () => upgrade(skill);
    row.append(label, meter, benefit, train);
    panel.querySelector('.career-skills').append(row);
    return {skill, rank, meter, benefit, train};
  });

  function redraw() {
    if (!career) return;
    for (const {skill, rank, meter, benefit, train} of rows) {
      const value = career.skills[skill.key];
      rank.textContent = 'Rank ' + value + '/10';
      for (const [i, tick] of Array.from(meter.children).entries()) tick.classList.toggle('earned', i < value);
      benefit.textContent = games[skill.game].title + ' · +' + value + '% starting ' + skill.resource;
      train.textContent = value >= 10 ? 'Max rank' : pending === skill.key ? 'Saving…' : 'Rank up';
      train.setAttribute('aria-label', train.textContent + ' ' + skill.name +
        (value < 10 ? ' to rank ' + (value + 1) + ' for 1 skill point' : ''));
      train.disabled = value >= 10 || career.unspent < 1 || !!pending;
    }
  }

  async function upgrade(skill) {
    if (pending || !career || career.unspent < 1 || career.skills[skill.key] >= 10) return;
    pending = skill.key;
    status.textContent = '';
    status.classList.remove('failed');
    redraw();
    try {
      await adapter.trainSkill(skill.key);
      status.textContent = skill.name + ' upgraded.';
    } catch (err) {
      status.classList.add('failed');
      status.textContent = err.message || 'Could not save this upgrade. Try again.';
    } finally {
      pending = undefined;
      redraw();
    }
  }

  return next => {
    career = next;
    panel.hidden = !career;
    if (!career) return;
    const {level, xp, unspent} = career;
    panel.querySelector('h3').textContent = 'Career · Level ' + number.format(level);
    panel.querySelector('.career-total').textContent = number.format(xp) + ' XP';
    progress.value = xp % 100;
    panel.querySelector('.career-next').textContent = (100 - progress.value) + ' XP to level ' + number.format(level + 1);
    panel.querySelector('.career-points').textContent = number.format(unspent) + (unspent === 1 ? ' skill point' : ' skill points') + ' available';
    redraw();
  };
}

function fillRecord(dialog, profile) {
  dialog.querySelector('h2').textContent = profile.name;
  const cards = Object.keys(games).map(key => recordCard(key, profile.stats.find(s => s.game === key)));
  dialog.querySelector('.record-games').replaceChildren(...cards);
  const history = dialog.querySelector('ol');
  history.replaceChildren(...profile.recent.map(resultRow));
  dialog.querySelector('.record-empty').hidden = history.childElementCount > 0;
}

export function portal(adapter) {
  const home = document.querySelector('#home');
  const mast = document.querySelector('.mast .wrap');
  const field = element('section', 'access-panel');
  field.setAttribute('aria-labelledby', 'access-heading');
  home.prepend(field);
  const account = element('button', 'account-toggle');
  account.type = 'button';
  account.setAttribute('aria-haspopup', 'dialog');
  account.innerHTML = '<span class="account-badge" aria-hidden="true"></span><span class="account-name"></span>' +
    '<span class="account-career" hidden>Career</span>' +
    '<svg width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" aria-hidden="true">' +
    '<path d="M3 21h18M6 17V9m6 8V3m6 14v-5"/></svg>';
  mast.append(account);
  const dialog = element('dialog', 'player-record');
  dialog.setAttribute('aria-labelledby', 'record-name');
  dialog.innerHTML = '<div class="record-head"><div class="type">Player record</div>' +
    '<button type="button" aria-label="Close player record" class="record-close">×</button></div>' +
    '<h2 id="record-name"></h2><section class="record-career" aria-labelledby="career-title" hidden></section>' +
    '<div class="record-games"></div><h3 class="record-recent">Recent matches</h3>' +
    '<p class="record-empty">Finish a match in either game to see its result here.</p><ol></ol>' +
    '<p class="access-error" role="alert"></p><button class="button outline record-logout">Sign out</button>';
  document.body.append(dialog);
  const showCareer = careerPanel(dialog.querySelector('.record-career'), adapter);
  const invitation = /^\/room\/([A-Z2-9]{7})$/.exec(location.pathname)?.[1];
  let profile, booted = false, stage, email = '', resendTimer, resendAt = 0;

  // The invitation stays in the URL until the authenticated lobby opens it.
  function screen(next, title, caption) {
    clearInterval(resendTimer);
    stage = next;
    const welcome = element('div', 'type', invitation ? 'Room ' + invitation : 'Online multiplayer');
    const heading = element('h1', '', title);
    heading.id = 'access-heading';
    field.replaceChildren(welcome, heading, element('p', 'access-caption', caption));
  }

  function unavailable(message) {
    screen('failed', 'Sign-in unavailable', message);
    addRetry();
  }

  function error(message) {
    if (stage === 'connecting' || field.querySelector('form[data-submitted]')) {
      screen('failed', 'Connection interrupted', 'Reload to try signing in again.');
      addRetry();
    }
    const where = dialog.open ? dialog : field;
    const node = where.querySelector('.access-error');
    if (where === field && field.hidden) {
      const notice = document.querySelector('#notice');
      notice.textContent = message;
      notice.hidden = false;
      setTimeout(() => { if (notice.textContent === message) notice.hidden = true; }, 4800);
    } else if (node) node.textContent = message;
  }

  function addRetry() {
    const retry = element('button', 'button primary', 'Reload');
    retry.onclick = () => location.reload();
    field.append(element('p', 'access-error'), retry);
  }

  async function signOut(e) {
    e.currentTarget.disabled = true;
    const target = e.currentTarget;
    try { await adapter.signOut(); }
    catch (err) { error(err.message || 'Could not sign out. Try again.'); target.disabled = false; }
  }

  account.onclick = () => {
    if (!profile?.name) return;
    dialog.querySelector('.career-status').textContent = '';
    fillRecord(dialog, profile);
    dialog.showModal();
    dialog.scrollTop = 0;
  };
  dialog.querySelector('.record-close').onclick = () => dialog.close();
  dialog.querySelector('.record-logout').onclick = signOut;

  function form(markup, cta, pending, action) {
    const form = element('form', 'access-form');
    form.innerHTML = markup + '<p id="access-message" class="access-error" role="alert"></p>' +
      '<button class="button primary" type="submit"></button>';
    const input = form.querySelector('input');
    const submit = form.querySelector('[type=submit]');
    const status = form.querySelector('.access-error');
    submit.textContent = cta;
    input.setAttribute('aria-describedby', 'access-message');
    input.oninput = () => { input.removeAttribute('aria-invalid'); status.textContent = ''; };
    form.onsubmit = async e => {
      e.preventDefault();
      if (submit.disabled) return;
      status.textContent = '';
      submit.disabled = true;
      input.readOnly = true;
      submit.textContent = pending;
      form.setAttribute('aria-busy', 'true');
      try {
        await action(input.value.trim());
        // A valid code can finish before the live profile subscription answers.
        if (form.isConnected) form.dataset.submitted = 'true';
      } catch (err) {
        if (!form.isConnected) return;
        status.textContent = err.message || 'Please try again.';
        submit.textContent = cta;
        submit.disabled = false;
        input.readOnly = false;
        input.setAttribute('aria-invalid', 'true');
        input.focus();
        input.select();
      } finally {
        form.removeAttribute('aria-busy');
      }
    };
    field.append(form);
    return input;
  }

  function showEmail(restore = false) {
    screen('email', 'Sign in to play', invitation
      ? 'Confirm your email to join the room. Your invite will stay here.'
      : 'Host a match, join friends and keep your record across both games.');
    const input = form('<label for="player-email">Email address</label>' +
      '<input type="email" id="player-email" autocomplete="email" autocapitalize="none" ' +
      'spellcheck="false" required maxlength="254" placeholder="you@example.com">',
      'Send sign-in code', 'Sending code…', async value => {
        email = value.toLowerCase();
        if (!/^[^\s@]+@[^\s@]+\.[^\s@]+$/.test(email)) throw Error('Enter a valid email address.');
        await adapter.requestCode(email);
        if (stage !== 'email') return;
        resendAt = Date.now() + 30000;
        showCode();
      });
    field.append(element('p', 'access-note', 'New player? Your first sign-in creates your account.'));
    if (restore) { input.value = email; input.focus(); input.select(); }
  }

  function showCode() {
    const masked = email[0] + '•••' + email.slice(email.lastIndexOf('@'));
    screen('code', 'Check your email', 'Enter the six-digit code we sent to ' + masked + '. It expires in 10 minutes.');
    const input = form('<label for="player-code">Sign-in code</label>' +
      '<input type="text" id="player-code" inputmode="numeric" autocomplete="one-time-code" ' +
      'pattern="[0-9]{6}" required maxlength="6" placeholder="000000">',
      'Verify code', 'Verifying…', async value => {
        await adapter.verifyCode(email, value);
      });
    input.onpaste = event => {
      const code = event.clipboardData?.getData('text').replace(/[\s-]/g, '');
      if (input.readOnly || !/^\d{6}$/.test(code)) return;
      event.preventDefault();
      input.value = code;
      input.dispatchEvent(new Event('input'));
    };
    const tools = element('div', 'access-tools');
    const change = element('button', '', 'Change email');
    const resend = element('button', '');
    const notice = element('p', 'access-note');
    notice.setAttribute('role', 'status');
    change.onclick = () => { if (!input.readOnly) showEmail(true); };
    function cooldown() {
      const left = Math.ceil((resendAt - Date.now()) / 1000);
      resend.disabled = left > 0;
      resend.textContent = left > 0 ? 'Resend in ' + left + 's' : 'Resend code';
      if (left <= 0) clearInterval(resendTimer);
    }
    resend.onclick = async () => {
      if (input.readOnly) return;
      resend.disabled = true;
      change.disabled = true;
      resend.textContent = 'Sending…';
      notice.textContent = '';
      input.readOnly = true;
      const submit = field.querySelector('[type=submit]');
      submit.disabled = true;
      try {
        await adapter.requestCode(email);
        if (!input.isConnected) return;
        input.value = '';
        input.dispatchEvent(new Event('input'));
        notice.textContent = 'New code sent. Use the latest email.';
        resendAt = Date.now() + 30000;
        resendTimer = setInterval(cooldown, 1000);
      } catch (err) {
        if (input.isConnected) error(err.message || 'Could not send a new code.');
      } finally {
        change.disabled = submit.disabled = input.readOnly = false;
        input.focus();
        cooldown();
      }
    };
    tools.append(change, resend);
    field.append(tools, notice);
    resendTimer = setInterval(cooldown, 1000);
    cooldown();
    input.focus();
  }

  function showName() {
    screen('name', 'Choose a name', 'Other players will see this name in both games.');
    const input = form('<label for="player-name">Player name</label>' +
      '<input type="text" id="player-name" autocomplete="nickname" required maxlength="20">',
      'Continue to lobby', 'Saving…', async name => {
        if (!/^[\p{L}\p{N} ._'-]{1,20}$/u.test(name)) throw Error('Use up to 20 letters, numbers, spaces, periods, underscores, apostrophes or hyphens.');
        await adapter.setName(name);
      });
    const back = element('button', 'access-logout', 'Sign out');
    back.onclick = signOut;
    field.append(back);
    input.focus();
  }

  async function update(next) {
    if (booted && (!next || next.id !== profile?.id)) {
      if (next !== undefined) location.reload();
      return;
    }
    profile = next;
    account.hidden = !next?.name;
    if (!next?.name) {
      document.querySelector('#portal').classList.add('signed-out');
      if (next === undefined) {
        if (!stage) screen('connecting', 'Connecting…', 'Checking your player account.');
      } else if (next === null) {
        if (stage !== 'email' && stage !== 'code') showEmail();
      } else if (stage !== 'name') showName();
      return;
    }
    account.querySelector('.account-name').textContent = next.name;
    account.querySelector('.account-badge').textContent = Array.from(next.name)[0]?.toUpperCase() || '';
    account.querySelector('.account-career').hidden = !next.career;
    account.setAttribute('aria-label', (next.career ? 'Career and player record for ' : 'Player record for ') + next.name);
    showCareer(next.career);
    if (dialog.open) fillRecord(dialog, next);
    if (booted) return;
    booted = true;
    email = '';
    screen('ready', 'Welcome', 'Opening the lobby…');
    field.hidden = true;
    document.querySelector('#portal').classList.remove('signed-out');
    try {
      await adapter.start(next);
    } catch (err) {
      account.hidden = true;
      document.querySelector('#portal').classList.add('signed-out');
      screen('failed', 'Lobby unavailable', 'Your account is signed in. Reload to try opening the lobby again.');
      field.hidden = false;
      addRetry();
      error(err.message || 'Could not open the lobby.');
    }
  }

  update(undefined);
  const coverUrl = '/covers.js';
  import(coverUrl).then(({paint}) => {
    if (booted) return;
    for (const cover of document.querySelectorAll('.cover')) {
      paint(cover.querySelector('canvas'), cover.dataset.game);
    }
  }).catch(() => {}); // Artwork must never block sign-in.
  return {update, error, unavailable};
}
