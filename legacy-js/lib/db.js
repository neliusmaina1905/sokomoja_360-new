//lib/db.js

import mongoose from 'mongoose'

// Ensure the MongoDB URI is set
const MONGODB_URI = process.env.MONGODB_URI
if (!MONGODB_URI) {
  throw new Error('❌ Please define the MONGODB_URI environment variable in .env.local')
}

/**
 * Global cached connection across hot‑reloads in development.
 * Prevents creating multiple connections during API route calls.
 */
let cached = global._mongo
if (!cached) {
  cached = global._mongo = { conn: null, promise: null }
}

async function dbConnect() {
  if (cached.conn) {
    return cached.conn
  }

  // Only log the attempt in development
  if (process.env.NODE_ENV !== 'production') {
    console.log('🔗 Connecting to MongoDB...')
  }

  if (!cached.promise) {
    const opts = {
      // these are the defaults in Mongoose 6+, but you can customize if needed:
      // useNewUrlParser: true,
      // useUnifiedTopology: true,
      bufferCommands: false,   // recommended
      serverSelectionTimeoutMS: 5000, // Fail fast on startup
    }

    cached.promise = mongoose
      .connect(MONGODB_URI, opts)
      .then((mongooseInstance) => {
        if (process.env.NODE_ENV !== 'production') {
          console.log(
            '✅ MongoDB connected:',
            mongooseInstance.connection.db.databaseName
          )
        }

        // Optional: Listen for disconnection (e.g. network drop)
        mongooseInstance.connection.on('disconnected', () => {
          console.warn('⚠️ MongoDB disconnected')
        })

        return mongooseInstance
      })
      .catch((err) => {
        console.error('❌ MongoDB connection error:', err)
        throw err
      })
  }

  cached.conn = await cached.promise
  return cached.conn
}

export default dbConnect
