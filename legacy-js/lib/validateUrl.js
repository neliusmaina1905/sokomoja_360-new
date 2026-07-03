// lib/validateUrl.js
export function normalizeUrl(url) {
    try {
      const u = new URL(url)
      if (u.protocol === 'http:' || u.protocol === 'https:') return u.toString()
    } catch {}
    return ''
  }
  