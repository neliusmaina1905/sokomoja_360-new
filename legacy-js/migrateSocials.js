// migrateSocials.js

// 1. Load any .env.local then fallback to .env
import dotenv from 'dotenv'
dotenv.config({ path: '.env.local' })
dotenv.config()  // loads .env

import mongoose from 'mongoose'
import User from './models/User.js'  // adjust if your path differs

;(async () => {
  try {
    const uri = process.env.MONGODB_URI
    if (!uri) {
      throw new Error('Missing MONGODB_URI in your environment—check your .env or .env.local')
    }

    // 2. Connect
    await mongoose.connect(uri, {
      useNewUrlParser: true,
      useUnifiedTopology: true,
    })
    console.log('🗄️  Connected to MongoDB')

    // 3. Migrate
    const res = await User.updateMany(
      {},
      [
        {
          $set: {
            facebook:  '$socialMedia.facebook',
            instagram: '$socialMedia.instagram',
            twitter:   '$socialMedia.twitter',
            linkedin:  '$socialMedia.linkedin',
            youtube:   '$socialMedia.youtube',
            tiktok:    '$socialMedia.tiktok',
            website:   '$socialMedia.website',
          }
        },
        { $unset: 'socialMedia' }
      ]
    )

    console.log(`✅ Migration complete. Matched ${res.matchedCount}, modified ${res.modifiedCount}.`)
  } catch (err) {
    console.error('❌ Migration failed:', err.message || err)
  } finally {
    process.exit(0)
  }
})()
