// lib/sanitize.js
import createDOMPurify from 'isomorphic-dompurify'
import { JSDOM } from 'jsdom'

// 1) Spin up a JSDOM window for server-side
const { window } = new JSDOM('')

// 2) Initialize DOMPurify against that window
const DOMPurify = createDOMPurify(window)

export function sanitize(html) {
  // 3) Strip everything except a small safe subset of tags/attributes
  return DOMPurify.sanitize(html, {
    ALLOWED_TAGS: ['b','i','em','strong','a','p','ul','ol','li','br'],
    ALLOWED_ATTR: ['href','title','target'],
    // ensure links open safely
    ADD_ATTR: ['rel'],
    FORCE_BODY: true
  })
}
