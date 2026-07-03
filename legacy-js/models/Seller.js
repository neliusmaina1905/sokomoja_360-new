
// models/Seller.js
import mongoose from 'mongoose';

const SellerSchema = new mongoose.Schema({
  fullName:    { type: String, required: true },
  businessName:{ type: String, required: true },
  category:    { type: String, default: '' },
  county:      { type: String, required: true },
  constituency:{ type: String, required: true },
  ward:        { type: String, required: true },
  // we’ll map “nearbyTown” from the form into this field:
  town:        { type: String, default: '' },

  email:       { type: String, required: true, unique: true },
  phone:       { type: String, required: true, unique: true },

  // 👇 new social‐media subdoc
  socialMedia: {
    facebook:  { type: String, default: '' },
    instagram: { type: String, default: '' },
    twitter:   { type: String, default: '' },
    linkedin:  { type: String, default: '' },
    youtube:   { type: String, default: '' },
    tiktok:    { type: String, default: '' },
    website:   { type: String, default: '' },
  },

  verified: {
    type: Boolean,
    default: false
  },
  createdAt: {
    type: Date,
    default: Date.now
  }
});

export default mongoose.models.Seller
  || mongoose.model('Seller', SellerSchema);
