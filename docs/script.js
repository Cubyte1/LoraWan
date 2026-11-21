(() => {
  const input = document.querySelector('#payload-input');
  const latOut = document.querySelector('#latitude');
  const lonOut = document.querySelector('#longitude');
  const error = document.querySelector('#payload-error');

  function signedInt32(bytes) {
    const value = ((bytes[0] << 24) | (bytes[1] << 16) | (bytes[2] << 8) | bytes[3]);
    return value;
  }

  function hemisphere(value, positive, negative) {
    if (value === 0) return '';
    return value < 0 ? negative : positive;
  }

  function decode() {
    const clean = input.value.replace(/\s+/g, '').replace(/^0x/i, '');
    if (!/^[0-9a-fA-F]{16}$/.test(clean)) {
      error.textContent = 'Please enter exactly 8 bytes (16 hexadecimal characters).';
      return;
    }
    const bytes = clean.match(/../g).map(pair => parseInt(pair, 16));
    const latitude = signedInt32(bytes.slice(0, 4)) / 1_000_000;
    const longitude = signedInt32(bytes.slice(4, 8)) / 1_000_000;
    if (Math.abs(latitude) > 90 || Math.abs(longitude) > 180) {
      error.textContent = 'Decoded values are outside valid latitude/longitude ranges.';
      return;
    }
    error.textContent = '';
    latOut.textContent = `${Math.abs(latitude).toFixed(6)}°`;
    lonOut.textContent = `${Math.abs(longitude).toFixed(6)}°`;
    latOut.nextElementSibling.textContent = hemisphere(latitude, 'NORTH', 'SOUTH');
    lonOut.nextElementSibling.textContent = hemisphere(longitude, 'EAST', 'WEST');
  }

  input.addEventListener('input', decode);
  decode();
})();
