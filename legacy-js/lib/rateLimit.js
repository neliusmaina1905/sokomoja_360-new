// lib/rateLimit.js
import { LRUCache } from 'lru-cache';

/**
 * rateLimit(options):
 *   - options.interval: how long to track counts (ms)
 *   - options.uniqueTokenPerInterval: max distinct tokens cached
 */
export function rateLimit(options) {
  const tokenCache = new LRUCache({
    max: options.uniqueTokenPerInterval || 500,
    ttl: options.interval || 60_000, // default 1m
  });

  return {
    check: (res, limit, token) =>
      new Promise((resolve, reject) => {
        const [count = 0] = tokenCache.get(token) || [];
        if (count >= limit) {
          return reject({ status: 429, message: 'Too many requests – slow down!' });
        }
        tokenCache.set(token, [count + 1]);
        resolve();
      }),
  };
}
