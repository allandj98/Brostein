// Fixed in already installed Windows binaries. Never derive from the next website.
const legacy = 'https://driv-allan.lovable.app';

export async function checkLegacyLogin(request = fetch) {
  const send = (path, options) => request(legacy + path, {
    ...options, redirect: 'manual', signal: AbortSignal.timeout(15000)
  });
  const account = await send('/konto');
  await account.body?.cancel();
  if (account.status !== 200 || !/^text\/html\b/i.test(account.headers.get('content-type')))
    throw Error('Old Windows account page unavailable or redirected: ' + account.status);

  // No link code. The handler rejects this before calling the database.
  const response = await send('/api/driv/claim', {
    method: 'POST', headers: { 'Content-Type': 'application/json' }, body: '{}'
  });
  if (response.status !== 400 || !/^application\/json\b/i.test(response.headers.get('content-type')) ||
      (await response.json())?.error !== 'invalid_code')
    throw Error('Unexpected legacy Windows claim response: ' + response.status);
}

if (import.meta.main) {
  await checkLegacyLogin();
  console.log('Old Windows account page and invalid-code response OK. Test successful login separately.');
}
